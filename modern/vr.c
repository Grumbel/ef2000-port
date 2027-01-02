/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#include "vr.h"

#include <dlfcn.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gl_api.h"

/* The platform types of the graphics bindings, without the headers of the
 * platforms: the handles come from the current context. */
typedef struct _XDisplay Display;
typedef struct __GLXFBConfigRec *GLXFBConfig;
typedef unsigned long GLXDrawable;
typedef struct __GLXcontextRec *GLXContext;
typedef void *EGLDisplay;
typedef void *EGLConfig;
typedef void *EGLContext;
typedef unsigned int EGLenum;
#define XR_USE_PLATFORM_XLIB
#define XR_USE_PLATFORM_EGL
#define XR_USE_GRAPHICS_API_OPENGL
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

#define HEAD_REACH    0.5f /* metres the head may move from the seat */
#define MAX_EXTENSIONS 256u
#define MAX_FORMATS    64u
#define MAX_IMAGES     16u

typedef struct eye_buffers {
    int width, height;
    GLuint texture, target;            /* the finished picture */
    GLuint multisampled, multisampled_target;
    XrSwapchain chain;
    XrSwapchainImageOpenGLKHR images[MAX_IMAGES];
    uint32_t image_count;
    GLuint chain_target;
} eye_buffers;

static struct {
    XrInstance instance;
    XrSystemId system;
    XrSession session;
    XrSpace space;
    XrEnvironmentBlendMode blend;
    XrTime display_time;
    XrView views[2];
    int running, exit_requested, frame_begun;
    int samples;
    int recentre;
    float seat_from_space[9], origin[3]; /* the seat in the LOCAL space */
    eye_buffers eyes[2];
} vr;

/* xrWaitFrame blocks until the headset wants the next frame. A thread of its
 * own calls it, so that the game goes on meanwhile. */
static struct {
    pthread_t thread;
    pthread_mutex_t lock;
    pthread_cond_t changed;
    enum { WAIT_NONE, WAIT_ASKED, WAIT_DONE, WAIT_QUIT } step;
    int started;
    XrResult result;
    XrFrameState state;
} waiter = { .lock = PTHREAD_MUTEX_INITIALIZER, .changed = PTHREAD_COND_INITIALIZER };

static void *wait_for_frames(void *unused)
{
    (void)unused;
    pthread_mutex_lock(&waiter.lock);
    for (;;) {
        XrFrameWaitInfo wait = { .type = XR_TYPE_FRAME_WAIT_INFO };
        XrFrameState state = { .type = XR_TYPE_FRAME_STATE };
        XrResult result;

        while (waiter.step != WAIT_ASKED && waiter.step != WAIT_QUIT)
            pthread_cond_wait(&waiter.changed, &waiter.lock);
        if (waiter.step == WAIT_QUIT)
            break;
        pthread_mutex_unlock(&waiter.lock);
        result = xrWaitFrame(vr.session, &wait, &state);
        pthread_mutex_lock(&waiter.lock);
        waiter.result = result;
        waiter.state = state;
        waiter.step = WAIT_DONE;
        pthread_cond_broadcast(&waiter.changed);
    }
    pthread_mutex_unlock(&waiter.lock);
    return NULL;
}

static void ask_for_frame(void)
{
    pthread_mutex_lock(&waiter.lock);
    waiter.step = WAIT_ASKED;
    pthread_cond_broadcast(&waiter.changed);
    pthread_mutex_unlock(&waiter.lock);
}

/* Let a wait under way finish and forget its frame. */
static void finish_waiting(void)
{
    pthread_mutex_lock(&waiter.lock);
    while (waiter.step == WAIT_ASKED)
        pthread_cond_wait(&waiter.changed, &waiter.lock);
    waiter.step = WAIT_NONE;
    pthread_mutex_unlock(&waiter.lock);
}

/* A function of the library that made the current context. SDL loads it
 * privately, so it is not among the program's own symbols. */
static void *context_function(const char *name)
{
    static const char *const libraries[] = { "libGLX.so.0", "libGL.so.1", "libEGL.so.1" };
    void *function = dlsym(RTLD_DEFAULT, name);
    unsigned i;

    for (i = 0; i < 3u && !function; ++i) {
        void *library = dlopen(libraries[i], RTLD_LAZY | RTLD_NOLOAD);
        if (library)
            function = dlsym(library, name);
    }
    return function;
}

static int current_glx(XrGraphicsBindingOpenGLXlibKHR *binding)
{
    GLXContext (*get_context)(void) = context_function("glXGetCurrentContext");
    Display *(*get_display)(void) = context_function("glXGetCurrentDisplay");
    GLXDrawable (*get_drawable)(void) = context_function("glXGetCurrentDrawable");
    int (*query)(Display *, GLXContext, int, int *) = context_function("glXQueryContext");
    GLXFBConfig *(*choose)(Display *, int, const int *, int *) =
        context_function("glXChooseFBConfig");
    void *(*visual)(Display *, GLXFBConfig) = context_function("glXGetVisualFromFBConfig");
    enum { FBCONFIG_ID = 0x8013, SCREEN = 0x800c };
    int id = 0, screen = 0, count = 0;

    if (!get_context || !get_display || !get_drawable)
        return 0;
    memset(binding, 0, sizeof(*binding));
    binding->type = XR_TYPE_GRAPHICS_BINDING_OPENGL_XLIB_KHR;
    binding->glxContext = get_context();
    if (!binding->glxContext)
        return 0;
    binding->xDisplay = get_display();
    binding->glxDrawable = get_drawable();
    if (query && choose && query(binding->xDisplay, binding->glxContext, FBCONFIG_ID, &id) == 0 &&
        query(binding->xDisplay, binding->glxContext, SCREEN, &screen) == 0) {
        const int attributes[] = { FBCONFIG_ID, id, 0 };
        GLXFBConfig *configs = choose(binding->xDisplay, screen, attributes, &count);
        if (configs && count > 0) {
            /* XVisualInfo starts with Visual *, VisualID. */
            unsigned long *info = visual ? visual(binding->xDisplay, configs[0]) : NULL;
            binding->glxFBConfig = configs[0];
            if (info)
                binding->visualid = (uint32_t)info[1];
        }
    }
    return 1;
}

static int current_egl(XrGraphicsBindingEGLMNDX *binding)
{
    EGLContext (*get_context)(void) = context_function("eglGetCurrentContext");
    EGLDisplay (*get_display)(void) = context_function("eglGetCurrentDisplay");
    unsigned (*query)(EGLDisplay, EGLContext, int, int *) = context_function("eglQueryContext");
    unsigned (*choose)(EGLDisplay, const int *, EGLConfig *, int, int *) =
        context_function("eglChooseConfig");
    enum { CONFIG_ID = 0x3028, NONE = 0x3038 };
    int id = 0, count = 0;

    memset(binding, 0, sizeof(*binding));
    binding->type = XR_TYPE_GRAPHICS_BINDING_EGL_MNDX;
    binding->getProcAddress =
        (PFN_xrEglGetProcAddressMNDX)context_function("eglGetProcAddress");
    if (!get_context || !get_display || !binding->getProcAddress)
        return 0;
    binding->context = get_context();
    if (!binding->context)
        return 0;
    binding->display = get_display();
    if (query && choose && query(binding->display, binding->context, CONFIG_ID, &id)) {
        const int attributes[] = { CONFIG_ID, id, NONE };
        choose(binding->display, attributes, &binding->config, 1, &count);
    }
    return 1;
}

static void clear_gl_errors(void)
{
    /* VR-6: SteamVR treats stale GL errors as its own and leaks swapchains. */
    int i;

    for (i = 0; i < 64 && gl.GetError && gl.GetError() != GL_NO_ERROR; ++i)
        ;
}

static int failed(const char *what, XrResult result)
{
    char name[XR_MAX_RESULT_STRING_SIZE] = "";

    if (vr.instance == XR_NULL_HANDLE ||
        XR_FAILED(xrResultToString(vr.instance, result, name)) || !name[0])
        snprintf(name, sizeof(name), "%d", (int)result);
    fprintf(stderr, "ef2000-modern: headset: %s: %s\n", what, name);
    return 0;
}

static int has_extension(const XrExtensionProperties *list, uint32_t count, const char *name)
{
    uint32_t i;

    for (i = 0; i < count; ++i)
        if (strcmp(list[i].extensionName, name) == 0)
            return 1;
    return 0;
}

static int create_instance(int use_egl)
{
    static XrExtensionProperties list[MAX_EXTENSIONS];
    const char *enabled[2] = { XR_KHR_OPENGL_ENABLE_EXTENSION_NAME,
                               XR_MNDX_EGL_ENABLE_EXTENSION_NAME };
    XrInstanceCreateInfo info = { .type = XR_TYPE_INSTANCE_CREATE_INFO };
    uint32_t count = 0, i;
    XrResult result;

    result = xrEnumerateInstanceExtensionProperties(NULL, 0, &count, NULL);
    if (XR_FAILED(result) || count > MAX_EXTENSIONS) {
        fputs("ef2000-modern: headset: no OpenXR runtime is active (start Monado, WiVRn or\n"
              "SteamVR, or set XR_RUNTIME_JSON)\n", stderr);
        return 0;
    }
    for (i = 0; i < count; ++i)
        list[i].type = XR_TYPE_EXTENSION_PROPERTIES;
    result = xrEnumerateInstanceExtensionProperties(NULL, count, &count, list);
    if (XR_FAILED(result))
        return failed("xrEnumerateInstanceExtensionProperties", result);
    if (!has_extension(list, count, enabled[0])) {
        fputs("ef2000-modern: headset: the OpenXR runtime does not support OpenGL\n", stderr);
        return 0;
    }
    if (use_egl && !has_extension(list, count, enabled[1])) {
        fputs("ef2000-modern: headset: the OpenXR runtime is too old for a Wayland window\n"
              "(missing XR_MNDX_egl_enable); update the runtime\n", stderr);
        return 0;
    }
    strcpy(info.applicationInfo.applicationName, "EF2000");
    info.applicationInfo.applicationVersion = 1;
    info.applicationInfo.apiVersion = XR_API_VERSION_1_0;
    info.enabledExtensionCount = use_egl ? 2u : 1u;
    info.enabledExtensionNames = enabled;
    result = xrCreateInstance(&info, &vr.instance);
    if (XR_FAILED(result)) {
        vr.instance = XR_NULL_HANDLE;
        return failed("xrCreateInstance (is the runtime running?)", result);
    }
    return 1;
}

static int make_buffers(eye_buffers *eye)
{
    int complete;

    gl.GenTextures(1, &eye->texture);
    gl.ActiveTexture(GL_TEXTURE0 + 7);
    gl.BindTexture(GL_TEXTURE_2D, eye->texture);
    gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, eye->width, eye->height, 0, GL_RGBA,
                  GL_UNSIGNED_BYTE, NULL);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl.GenFramebuffers(1, &eye->chain_target);
    gl.GenFramebuffers(1, &eye->target);
    gl.BindFramebuffer(GL_FRAMEBUFFER, eye->target);
    gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, eye->texture, 0);
    complete = gl.CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    if (vr.samples > 1) {
        gl.GenRenderbuffers(1, &eye->multisampled);
        gl.BindRenderbuffer(GL_RENDERBUFFER, eye->multisampled);
        gl.RenderbufferStorageMultisample(GL_RENDERBUFFER, vr.samples, GL_RGBA8, eye->width,
                                          eye->height);
        gl.GenFramebuffers(1, &eye->multisampled_target);
        gl.BindFramebuffer(GL_FRAMEBUFFER, eye->multisampled_target);
        gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER,
                                   eye->multisampled);
        complete &= gl.CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    }
    gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
    if (!complete)
        fputs("ef2000-modern: headset: no framebuffer for the eyes\n", stderr);
    return complete;
}

/* The palette's colours are sRGB values and are written as they are. */
static int64_t choose_format(void)
{
    int64_t formats[MAX_FORMATS], choice = 0;
    uint32_t count = 0, i;

    if (XR_FAILED(xrEnumerateSwapchainFormats(vr.session, 0, &count, NULL)) || count == 0u)
        return 0;
    if (count > MAX_FORMATS ||
        XR_FAILED(xrEnumerateSwapchainFormats(vr.session, count, &count, formats)))
        return 0;
    choice = formats[0];
    for (i = 0; i < count; ++i)
        if (formats[i] == GL_SRGB8_ALPHA8 ||
            (formats[i] == GL_RGBA8 && choice != GL_SRGB8_ALPHA8))
            choice = formats[i];
    if (choice != GL_SRGB8_ALPHA8)
        fputs("ef2000-modern: headset: no sRGB pictures; colours may be off\n", stderr);
    return choice;
}

static int create_swapchain(eye_buffers *eye, const XrViewConfigurationView *view, int64_t format)
{
    XrSwapchainCreateInfo info = { .type = XR_TYPE_SWAPCHAIN_CREATE_INFO };
    XrResult result;
    uint32_t i;

    info.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
    info.format = format;
    info.sampleCount = 1;
    info.width = view->recommendedImageRectWidth;
    info.height = view->recommendedImageRectHeight;
    info.faceCount = info.arraySize = info.mipCount = 1;
    eye->width = (int)info.width;
    eye->height = (int)info.height;
    result = xrCreateSwapchain(vr.session, &info, &eye->chain);
    if (XR_FAILED(result))
        return failed("xrCreateSwapchain", result);
    for (i = 0; i < MAX_IMAGES; ++i)
        eye->images[i].type = XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_KHR;
    result = xrEnumerateSwapchainImages(eye->chain, MAX_IMAGES, &eye->image_count,
                                        (XrSwapchainImageBaseHeader *)eye->images);
    if (XR_FAILED(result))
        return failed("xrEnumerateSwapchainImages", result);
    return make_buffers(eye);
}

static int create_session(const void *binding)
{
    PFN_xrGetOpenGLGraphicsRequirementsKHR get_requirements = NULL;
    XrGraphicsRequirementsOpenGLKHR requirements = {
        .type = XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_KHR };
    XrSystemGetInfo get = { .type = XR_TYPE_SYSTEM_GET_INFO };
    XrInstanceProperties runtime = { .type = XR_TYPE_INSTANCE_PROPERTIES };
    XrSystemProperties headset = { .type = XR_TYPE_SYSTEM_PROPERTIES };
    XrViewConfigurationView views[2] = { { .type = XR_TYPE_VIEW_CONFIGURATION_VIEW },
                                         { .type = XR_TYPE_VIEW_CONFIGURATION_VIEW } };
    XrSessionCreateInfo session = { .type = XR_TYPE_SESSION_CREATE_INFO };
    XrReferenceSpaceCreateInfo space = { .type = XR_TYPE_REFERENCE_SPACE_CREATE_INFO };
    uint32_t count = 0;
    int64_t format;
    XrResult result;
    int i;

    get.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    result = xrGetSystem(vr.instance, &get, &vr.system);
    if (XR_FAILED(result))
        return failed(result == XR_ERROR_FORM_FACTOR_UNAVAILABLE ?
                      "no headset is connected" : "xrGetSystem", result);
    /* Has to be asked before a session is created. */
    xrGetInstanceProcAddr(vr.instance, "xrGetOpenGLGraphicsRequirementsKHR",
                          (PFN_xrVoidFunction *)&get_requirements);
    if (get_requirements)
        get_requirements(vr.instance, vr.system, &requirements);
    result = xrEnumerateViewConfigurationViews(vr.instance, vr.system,
                                               XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 2,
                                               &count, views);
    if (XR_FAILED(result) || count != 2u)
        return failed("no stereo view", result);
    vr.blend = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    {
        XrEnvironmentBlendMode modes[8];
        if (XR_SUCCEEDED(xrEnumerateEnvironmentBlendModes(vr.instance, vr.system,
                         XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 8, &count, modes)) && count)
            vr.blend = modes[0];
    }
    session.next = binding;
    session.systemId = vr.system;
    clear_gl_errors();
    result = xrCreateSession(vr.instance, &session, &vr.session);
    if (XR_FAILED(result))
        return failed("xrCreateSession", result);
    space.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
    space.poseInReferenceSpace.orientation.w = 1.0f;
    result = xrCreateReferenceSpace(vr.session, &space, &vr.space);
    if (XR_FAILED(result))
        return failed("xrCreateReferenceSpace", result);
    format = choose_format();
    if (!format)
        return failed("no picture format", XR_ERROR_SWAPCHAIN_FORMAT_UNSUPPORTED);
    clear_gl_errors();
    for (i = 0; i < 2; ++i)
        if (!create_swapchain(&vr.eyes[i], &views[i], format))
            return 0;
    xrGetInstanceProperties(vr.instance, &runtime);
    xrGetSystemProperties(vr.instance, vr.system, &headset);
    fprintf(stderr, "ef2000-modern: headset: %s, %s, %dx%d per eye, %d samples\n",
            runtime.runtimeName, headset.systemName, vr.eyes[0].width, vr.eyes[0].height,
            vr.samples);
    return 1;
}

int ef_vr_open(int samples)
{
    static const char *const needed[] = { "libuuid.so.1", "libGL.so.1", "libEGL.so.1",
                                          "libvulkan.so.1" };
    XrGraphicsBindingOpenGLXlibKHR glx;
    XrGraphicsBindingEGLMNDX egl;
    GLint limit = 0;
    int use_glx;
    unsigned i;

    memset(&vr, 0, sizeof(vr));
    memcpy(vr.seat_from_space, ef_unturned, sizeof(vr.seat_from_space));
    if (gl.es) {
        fputs("ef2000-modern: headset: needs OpenGL 3.3, not OpenGL ES\n", stderr);
        return 0;
    }
    use_glx = current_glx(&glx);
    if (!use_glx && !current_egl(&egl)) {
        fputs("ef2000-modern: headset: the window uses neither GLX nor EGL\n", stderr);
        return 0;
    }
    /* SteamVR's runtime needs these and looks them up by name only. Loaded
     * from this program's search path they are found; missing ones do not
     * matter to other runtimes. */
    for (i = 0; i < 4u; ++i)
        dlopen(needed[i], RTLD_NOW | RTLD_GLOBAL);
    gl.GetIntegerv(GL_MAX_SAMPLES, &limit);
    vr.samples = samples < limit ? samples : limit;
    if (!create_instance(!use_glx) ||
        !create_session(use_glx ? (const void *)&glx : (const void *)&egl)) {
        ef_vr_close();
        return 0;
    }
    waiter.step = WAIT_NONE;
    waiter.started = pthread_create(&waiter.thread, NULL, wait_for_frames, NULL) == 0;
    if (!waiter.started) {
        fputs("ef2000-modern: headset: cannot start a thread\n", stderr);
        ef_vr_close();
        return 0;
    }
    return 1;
}

void ef_vr_close(void)
{
    int i;

    if (waiter.started) {
        finish_waiting();
        pthread_mutex_lock(&waiter.lock);
        waiter.step = WAIT_QUIT;
        pthread_cond_broadcast(&waiter.changed);
        pthread_mutex_unlock(&waiter.lock);
        pthread_join(waiter.thread, NULL);
        waiter.started = 0;
    }
    for (i = 0; i < 2; ++i) {
        eye_buffers *eye = &vr.eyes[i];
        if (eye->chain != XR_NULL_HANDLE) {
            xrDestroySwapchain(eye->chain);
            eye->chain = XR_NULL_HANDLE;
        }
        if (eye->chain_target && gl.DeleteFramebuffers)
            gl.DeleteFramebuffers(1, &eye->chain_target);
        if (eye->target && gl.DeleteFramebuffers)
            gl.DeleteFramebuffers(1, &eye->target);
        if (eye->multisampled_target && gl.DeleteFramebuffers)
            gl.DeleteFramebuffers(1, &eye->multisampled_target);
        if (eye->multisampled && gl.DeleteRenderbuffers)
            gl.DeleteRenderbuffers(1, &eye->multisampled);
        if (eye->texture && gl.DeleteTextures)
            gl.DeleteTextures(1, &eye->texture);
        memset(eye, 0, sizeof(*eye));
    }
    if (vr.space != XR_NULL_HANDLE) {
        xrDestroySpace(vr.space);
        vr.space = XR_NULL_HANDLE;
    }
    if (vr.session != XR_NULL_HANDLE)
        xrDestroySession(vr.session);
    if (vr.instance != XR_NULL_HANDLE)
        xrDestroyInstance(vr.instance);
    vr.session = XR_NULL_HANDLE;
    vr.instance = XR_NULL_HANDLE;
    vr.running = 0;
    vr.frame_begun = 0;
}

static void poll_events(void)
{
    XrEventDataBuffer event = { .type = XR_TYPE_EVENT_DATA_BUFFER };
    XrResult result;

    while ((result = xrPollEvent(vr.instance, &event)) == XR_SUCCESS) {
        if (event.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
            XrSessionState state = ((XrEventDataSessionStateChanged *)&event)->state;
            if (state == XR_SESSION_STATE_READY) {
                XrSessionBeginInfo begin = { .type = XR_TYPE_SESSION_BEGIN_INFO };
                begin.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
                vr.running = XR_SUCCEEDED(xrBeginSession(vr.session, &begin));
            } else if (state == XR_SESSION_STATE_STOPPING) {
                vr.running = 0;
                finish_waiting();
                xrEndSession(vr.session);
            } else if (state == XR_SESSION_STATE_EXITING ||
                       state == XR_SESSION_STATE_LOSS_PENDING) {
                vr.running = 0;
                vr.exit_requested = 1;
            }
        } else if (event.type == XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING) {
            /* VR-5: recentering in the runtime resets our own offset. */
            memcpy(vr.seat_from_space, ef_unturned, sizeof(vr.seat_from_space));
            memset(vr.origin, 0, sizeof(vr.origin));
            vr.recentre = 0;
        } else if (event.type == XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING) {
            vr.running = 0;
            vr.exit_requested = 1;
        }
        memset(&event, 0, sizeof(event));
        event.type = XR_TYPE_EVENT_DATA_BUFFER;
    }
    if (XR_FAILED(result)) {
        /* VR-1: a runtime crash has no exit event; xrPollEvent fails instead. */
        failed("OpenXR runtime connection lost (xrPollEvent)", result);
        vr.running = 0;
        vr.exit_requested = 1;
    }
}

static void end_frame(int with_picture)
{
    XrCompositionLayerProjectionView views[2];
    XrCompositionLayerProjection layer = { .type = XR_TYPE_COMPOSITION_LAYER_PROJECTION };
    const XrCompositionLayerBaseHeader *layers[1] = { (XrCompositionLayerBaseHeader *)&layer };
    XrFrameEndInfo end = { .type = XR_TYPE_FRAME_END_INFO };
    int i;

    if (!vr.frame_begun)
        return;
    vr.frame_begun = 0;
    memset(views, 0, sizeof(views));
    for (i = 0; i < 2; ++i) {
        views[i].type = XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW;
        views[i].pose = vr.views[i].pose;
        views[i].fov = vr.views[i].fov;
        views[i].subImage.swapchain = vr.eyes[i].chain;
        views[i].subImage.imageRect.extent.width = vr.eyes[i].width;
        views[i].subImage.imageRect.extent.height = vr.eyes[i].height;
    }
    layer.space = vr.space;
    layer.viewCount = 2;
    layer.views = views;
    end.displayTime = vr.display_time;
    end.environmentBlendMode = vr.blend;
    end.layerCount = with_picture ? 1u : 0u;
    end.layers = with_picture ? layers : NULL;
    xrEndFrame(vr.session, &end);
}

/* OpenXR's axes are right, up, backward. */
static void eye_position(const XrView *view, float out[3])
{
    out[0] = view->pose.position.x;
    out[1] = -view->pose.position.y;
    out[2] = -view->pose.position.z;
}

static void locate_eyes(ef_eye eyes[2], int tracked)
{
    float space_from_eye[2][9], place[2][3] = { { 0 } }, middle[3], moved[3], reach, keep;
    int i, k;

    for (i = 0; i < 2; ++i) {
        const XrQuaternionf *q = &vr.views[i].pose.orientation;
        const float parts[4] = { q->x, q->y, q->z, q->w };
        ef_matrix_from_openxr(parts, space_from_eye[i]);
        eye_position(&vr.views[i], place[i]);
    }
    for (k = 0; k < 3; ++k)
        middle[k] = (place[0][k] + place[1][k]) / 2;
    if (vr.recentre) {
        float head[9], turn;
        ef_matrix_midway(space_from_eye[0], space_from_eye[1], head);
        turn = atan2f(head[2], head[8]) * (180.0f / 3.14159265f);
        ef_matrix_from_angles(-turn, 0, 0, vr.seat_from_space);
        memcpy(vr.origin, middle, sizeof(vr.origin));
        vr.recentre = 0;
    }
    for (k = 0; k < 3; ++k)
        moved[k] = tracked ? middle[k] - vr.origin[k] : 0.0f;
    reach = sqrtf(moved[0] * moved[0] + moved[1] * moved[1] + moved[2] * moved[2]);
    keep = reach > HEAD_REACH ? HEAD_REACH / reach : 1.0f;
    for (i = 0; i < 2; ++i) {
        const float *m = vr.seat_from_space;
        float seat_from_eye[9], p[3];

        ef_matrix_multiply(m, space_from_eye[i], seat_from_eye);
        ef_matrix_transpose(seat_from_eye, eyes[i].from_seat);
        for (k = 0; k < 3; ++k)
            p[k] = moved[k] * keep + place[i][k] - middle[k];
        for (k = 0; k < 3; ++k)
            eyes[i].position[k] = m[3 * k] * p[0] + m[3 * k + 1] * p[1] + m[3 * k + 2] * p[2];
        eyes[i].left = tanf(vr.views[i].fov.angleLeft);
        eyes[i].right = tanf(vr.views[i].fov.angleRight);
        eyes[i].top = -tanf(vr.views[i].fov.angleUp);
        eyes[i].bottom = -tanf(vr.views[i].fov.angleDown);
    }
}

int ef_vr_waiting(void)
{
    int step;

    poll_events();
    if (!vr.running)
        return 0;
    pthread_mutex_lock(&waiter.lock);
    step = waiter.step;
    pthread_mutex_unlock(&waiter.lock);
    if (step == WAIT_NONE)
        ask_for_frame();
    return step != WAIT_DONE;
}

enum ef_vr_step ef_vr_begin(ef_eye eyes[2])
{
    XrFrameState state;
    XrFrameBeginInfo begin = { .type = XR_TYPE_FRAME_BEGIN_INFO };
    XrViewLocateInfo locate = { .type = XR_TYPE_VIEW_LOCATE_INFO };
    XrViewState found = { .type = XR_TYPE_VIEW_STATE };
    uint32_t count = 0;

    if (!vr.running)
        return EF_VR_IDLE;
    finish_waiting(); /* it has, see ef_vr_waiting */
    state = waiter.state;
    if (XR_FAILED(waiter.result) || XR_FAILED(xrBeginFrame(vr.session, &begin)))
        return EF_VR_IDLE;
    ask_for_frame();
    vr.frame_begun = 1;
    vr.display_time = state.predictedDisplayTime;
    locate.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    locate.displayTime = vr.display_time;
    locate.space = vr.space;
    memset(vr.views, 0, sizeof(vr.views));
    vr.views[0].type = vr.views[1].type = XR_TYPE_VIEW;
    if (!state.shouldRender ||
        XR_FAILED(xrLocateViews(vr.session, &locate, &found, 2, &count, vr.views)) ||
        count != 2u || !(found.viewStateFlags & XR_VIEW_STATE_ORIENTATION_VALID_BIT)) {
        end_frame(0);
        return EF_VR_SKIP;
    }
    locate_eyes(eyes, (found.viewStateFlags & XR_VIEW_STATE_POSITION_VALID_BIT) != 0);
    return EF_VR_RENDER;
}

void ef_vr_begin_eye(int index)
{
    eye_buffers *eye = &vr.eyes[index];

    gl.BindFramebuffer(GL_FRAMEBUFFER,
                       eye->multisampled ? eye->multisampled_target : eye->target);
    gl.Disable(GL_FRAMEBUFFER_SRGB);
    gl.Viewport(0, 0, eye->width, eye->height);
}

static void copy_picture(GLuint from, GLuint to, const eye_buffers *eye)
{
    gl.BindFramebuffer(GL_READ_FRAMEBUFFER, from);
    gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, to);
    gl.BlitFramebuffer(0, 0, eye->width, eye->height, 0, 0, eye->width, eye->height,
                       GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

void ef_vr_end_eye(int index)
{
    XrSwapchainImageAcquireInfo acquire = { .type = XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO };
    XrSwapchainImageWaitInfo wait = { .type = XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO };
    XrSwapchainImageReleaseInfo release = { .type = XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO };
    eye_buffers *eye = &vr.eyes[index];
    uint32_t image = 0;

    if (eye->multisampled)
        copy_picture(eye->multisampled_target, eye->target, eye);
    clear_gl_errors();
    if (XR_SUCCEEDED(xrAcquireSwapchainImage(eye->chain, &acquire, &image))) {
        wait.timeout = XR_INFINITE_DURATION;
        if (XR_SUCCEEDED(xrWaitSwapchainImage(eye->chain, &wait)) && image < eye->image_count) {
            gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, eye->chain_target);
            gl.FramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                    eye->images[image].image, 0);
            copy_picture(eye->target, eye->chain_target, eye);
        }
        xrReleaseSwapchainImage(eye->chain, &release);
    }
    gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
}

void ef_vr_end(void)
{
    clear_gl_errors();
    end_frame(1);
}

void ef_vr_mirror(int width, int height)
{
    const eye_buffers *eye = &vr.eyes[0];
    int w = width, h = width * eye->height / eye->width;

    /* Fill the window with the middle of the picture. */
    if (h < height) {
        h = height;
        w = height * eye->width / eye->height;
    }
    gl.BindFramebuffer(GL_READ_FRAMEBUFFER, eye->target);
    gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    gl.BlitFramebuffer(0, 0, eye->width, eye->height, (width - w) / 2, (height - h) / 2,
                       (width + w) / 2, (height + h) / 2, GL_COLOR_BUFFER_BIT, GL_LINEAR);
    gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
}

void ef_vr_recentre(void)
{
    vr.recentre = 1;
}

int ef_vr_exit_requested(void)
{
    return vr.exit_requested;
}
