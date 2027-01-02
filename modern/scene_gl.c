/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* The renderer keeps the game's 256 colours: textures hold palette indices,
 * the shader applies the game's shade tables and then the palette.
 *
 * The world is one draw call in the game's own back-to-front order without
 * a depth buffer. Blending is always (ONE, SRC_ALPHA): alpha is the share
 * of the picture behind that stays visible, 0 for opaque pixels. */

#include "scene_gl.h"

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "gl_api.h"

#define PAGES_PER_ROW 8
#define PAGE_SIZE 256
#define ATLAS_SIZE (PAGES_PER_ROW * PAGE_SIZE)
#define FINE_PER_ROW 2 /* the shader knows this too */

enum texture_unit { UNIT_PALETTE, UNIT_LOOKUP, UNIT_PAGES, UNIT_BLEND, UNIT_LAYER, UNIT_FINE, UNIT_HOST_OVERLAY, UNITS };
enum attribute { ATTRIBUTE_POSITION, ATTRIBUTE_TEXTURE, ATTRIBUTE_KIND };

typedef struct remap_fit { uint8_t rgba[4]; } remap_fit;

static struct {
    GLuint world, sky, layer, screen, host_overlay;
    GLint world_matrix, world_from_head, world_horizon, layer_matrix, screen_matrix, layer_key, host_overlay_matrix;
    GLint sky_world_from_eye, sky_frustum, sky_horizon, sky_mid, sky_zenith, sky_ground;
    GLuint buffer, quad, vertex_array;
    GLint layer_size;
    GLuint palette, lookup, pages, blend, fine, layers[EF_GL_LAYERS], host_overlay_tex;
    unsigned layer_width[EF_GL_LAYERS], layer_height[EF_GL_LAYERS];
    uint32_t fine_version[EF_SCENE_FINE_PAGES];
    unsigned vertices;
    uint8_t colours[256][3]; /* 8 bits per channel */
    int palette_changed;
    uint32_t page_address[EF_SCENE_MAX_PAGES];
    uint8_t page_texels[EF_SCENE_MAX_PAGES][EF_SCENE_PAGE_BYTES];
    uint8_t blend_table[256][256];
    remap_fit fits[2][256]; /* by lookup, by texel of the blend table */
} state;

/* The two shading languages differ in names only. Without derivatives a
 * reduced picture of the HUD or a display is a little rougher. */
static const char header_330[] =
    "#version 330 core\n"
    "#ifdef VERTEX\n#define attribute in\n#define varying out\n"
    "#else\n#define varying in\nout vec4 fragment;\n#define gl_FragColor fragment\n#endif\n"
    "#define texture2D texture\n";
static const char header_100[] =
    "#version 100\n"
    "#ifndef VERTEX\n#extension GL_OES_standard_derivatives : enable\n#endif\n"
    "#ifndef VERTEX\n#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n"
    "#else\nprecision mediump float;\n#endif\n#endif\n";

/* Smooth pictures made of palette indices: look up the colours first, then
 * blend them. A texel can be transparent, so the results are multiplied by
 * the opacity, and alpha is the transparency. Needs "vec4 fine_texel(vec2)",
 * which takes the middle of a texel. */
#define SMOOTH_SAMPLING \
    "vec4 blend_texels(vec2 at) {\n" \
    "    vec2 corner = floor(at - 0.5) + 0.5;\n" \
    "    vec2 part = at - corner;\n" \
    "    return mix(mix(fine_texel(corner), fine_texel(corner + vec2(1.0, 0.0)), part.x),\n" \
    "               mix(fine_texel(corner + vec2(0.0, 1.0)), fine_texel(corner + 1.0), part.x),\n" \
    "               part.y);\n" \
    "}\n" \
    /* Several samples where the picture is reduced. */ \
    "vec4 smooth_texels(vec2 at, vec2 dx, vec2 dy) {\n" \
    "    if (max(dot(dx, dx), dot(dy, dy)) < 1.2)\n" \
    "        return blend_texels(at);\n" \
    "    dx *= 0.25;\n" \
    "    dy *= 0.25;\n" \
    "    return (blend_texels(at - dx - dy) + blend_texels(at + dx - dy) +\n" \
    "            blend_texels(at - dx + dy) + blend_texels(at + dx + dy)) * 0.25;\n" \
    "}\n" \
    "#if __VERSION__ >= 330 || defined(GL_OES_standard_derivatives)\n" \
    "#define STEP_X(at) dFdx(at)\n" \
    "#define STEP_Y(at) dFdy(at)\n" \
    "#else\n" \
    "#define STEP_X(at) vec2(0.0)\n" \
    "#define STEP_Y(at) vec2(0.0)\n" \
    "#endif\n"

static const char world_vertex[] =
    "uniform mat4 matrix;\n"
    "uniform mat3 world_from_head;\n"
    "attribute vec4 position;\n"
    "attribute vec4 texture_position;\n" /* u, v, page, lookup */
    "attribute vec4 kind_value;\n" /* kind, value, tile width and height */
    "varying vec4 tex;\n"
    "varying vec4 kind;\n"
    "varying vec3 world_pos;\n"
    "void main() {\n"
    "    tex = texture_position;\n"
    "    kind = kind_value;\n"
    "    world_pos = position.w > 0.5 ? world_from_head * position.xyz : vec3(0.0);\n"
    "    gl_Position = matrix * position;\n"
    "}\n";

static const char world_fragment[] =
    "uniform sampler2D palette;\n"
    "uniform sampler2D lookups;\n"
    "uniform sampler2D pages;\n"
    "uniform sampler2D blends;\n"
    "uniform sampler2D fine_pages;\n"
    "uniform vec3 horizon_col;\n"
    "varying vec4 tex;\n"
    "varying vec4 kind;\n"
    "varying vec3 world_pos;\n"
    "vec3 colour(float index) {\n"
    "    return texture2D(palette, vec2((index + 0.5) / 256.0, 0.5)).rgb;\n"
    "}\n"
    "float byte_at(sampler2D map, vec2 at) {\n"
    "    return floor(texture2D(map, at).r * 255.0 + 0.5);\n"
    "}\n"
    "float shade(float index) {\n"
    "    float row = floor(tex.w + 0.5);\n"
    "    return byte_at(lookups, (vec2(index, row) + 0.5) / 256.0);\n"
    "}\n"
    "float texel() {\n"
    "    float page = floor(tex.z + 0.5);\n"
    "    vec2 cell = vec2(mod(page, 8.0), floor(page / 8.0));\n"
    "    vec2 at = floor(mod(tex.xy, floor(kind.zw + 0.5)));\n"
    "    return byte_at(pages, (cell + (at + 0.5) / 256.0) / 8.0);\n"
    "}\n"
    /* Premultiplied colour-space bilinear filtering on 8-bit indexed pages. */
    "vec4 sample_page_texel(vec2 at_int, bool masked) {\n"
    "    float page = floor(tex.z + 0.5);\n"
    "    vec2 cell = vec2(mod(page, 8.0), floor(page / 8.0));\n"
    "    vec2 tile = max(floor(kind.zw + 0.5), vec2(1.0));\n"
    "    vec2 wrapped = mod(at_int, tile);\n"
    "    float index = byte_at(pages, (cell + (wrapped + 0.5) / 256.0) / 8.0);\n"
    "    if (masked && index < 0.5)\n"
    "        return vec4(0.0, 0.0, 0.0, 1.0);\n"
    "    return vec4(colour(shade(index)), 0.0);\n"
    "}\n"
    "vec4 filtered_texel(bool masked) {\n"
    "    vec2 pos = tex.xy - 0.5;\n"
    "    vec2 base = floor(pos);\n"
    "    vec2 f = pos - base;\n"
    "    vec4 c00 = sample_page_texel(base, masked);\n"
    "    vec4 c10 = sample_page_texel(base + vec2(1.0, 0.0), masked);\n"
    "    vec4 c01 = sample_page_texel(base + vec2(0.0, 1.0), masked);\n"
    "    vec4 c11 = sample_page_texel(base + vec2(1.0, 1.0), masked);\n"
    "    return mix(mix(c00, c10, f.x), mix(c01, c11, f.x), f.y);\n"
    "}\n"
    /* A display of the cockpit: 1024x768 texels, two such pages side by side. */
    "vec4 fine_texel(vec2 at) {\n"
    "    float page = floor(kind.y + 0.5) - 1.0;\n"
    "    vec2 cell = vec2(mod(page, 2.0), floor(page / 2.0));\n"
    "    vec2 place = clamp(at, vec2(0.5), vec2(1023.5, 767.5));\n"
    "    float index = byte_at(fine_pages, (cell * vec2(1024.0, 768.0) + place) /\n"
    "                                      vec2(2048.0, 3072.0));\n"
    "    return kind.x > 2.5 && index < 0.5 ? vec4(0.0, 0.0, 0.0, 1.0)\n"
    "                                       : vec4(colour(shade(index)), 0.0);\n"
    "}\n"
    SMOOTH_SAMPLING
    "vec4 shade_and_haze(vec4 out_col, vec3 dxp, vec3 dyp, bool lit) {\n"
    "    float cam_dist = length(world_pos);\n"
    "    if (cam_dist <= 0.001 || out_col.a >= 0.999)\n"
    "        return out_col;\n"
    "    vec3 ray = world_pos / cam_dist;\n"
    "    vec3 sun_dir = normalize(vec3(0.45, -0.32, 0.83));\n"
    "    float daylight = clamp((horizon_col.r + horizon_col.g + horizon_col.b) * 0.85, 0.0, 1.0);\n"
    "    float opacity = 1.0 - out_col.a;\n"
    "    vec3 rgb = out_col.rgb;\n"
    "    if (lit && cam_dist > 6.0 && daylight > 0.05) {\n"
    "        vec3 n = cross(dxp, dyp);\n"
    "        float nlen = length(n);\n"
    "        if (nlen > 1e-6) {\n"
    "            n /= nlen;\n"
    "            if (dot(n, ray) > 0.0) n = -n;\n"
    "            float ndotl = max(dot(n, sun_dir), 0.0);\n"
    "            float up_hemi = clamp(-n.y * 0.5 + 0.5, 0.0, 1.0);\n"
    "            rgb *= mix(1.0, 0.84 + 0.24 * ndotl + 0.08 * up_hemi, daylight);\n"
    "        }\n"
    "    }\n"
    "    if (cam_dist > 2200.0) {\n"
    "        float fog = clamp(1.0 - exp(-(cam_dist - 2200.0) * 0.00038), 0.0, 0.85);\n"
    "        float sun_dot = max(dot(ray, sun_dir), 0.0);\n"
    "        float mie = pow(sun_dot, 12.0) * 0.22 + pow(sun_dot, 256.0) * 0.35;\n"
    "        vec3 mist_col = horizon_col + vec3(1.0, 0.93, 0.82) * (mie * daylight);\n"
    "        rgb = mix(rgb, mist_col * opacity, fog);\n"
    "    }\n"
    "    float grain = fract(52.9829 * fract(dot(gl_FragCoord.xy, vec2(0.06711, 0.00584)))) - 0.5;\n"
    "    return vec4(clamp(rgb + (grain / 255.0) * opacity, 0.0, 1.0), out_col.a);\n"
    "}\n"
    "void main() {\n"
    /* Before any branch, where derivatives are defined. */
    "    vec2 dx = STEP_X(tex.xy * 4.0);\n"
    "    vec2 dy = STEP_Y(tex.xy * 4.0);\n"
    "#if __VERSION__ >= 330 || defined(GL_OES_standard_derivatives)\n"
    "    vec3 dxp = dFdx(world_pos);\n"
    "    vec3 dyp = dFdy(world_pos);\n"
    "#else\n"
    "    vec3 dxp = vec3(0.0);\n"
    "    vec3 dyp = vec3(0.0);\n"
    "#endif\n"
    "    vec4 out_col;\n"
    "    bool lit = true;\n"
    "    if (kind.x < 0.5) {\n"        /* EF_SCENE_SOLID */
    "        out_col = vec4(colour(floor(kind.y + 0.5)), 0.0);\n"
    "    } else if (kind.x < 1.5) {\n" /* EF_SCENE_SHADED, blended between steps */
    "        float value = clamp(kind.y, 0.0, 255.0);\n"
    "        float below = floor(value);\n"
    "        vec3 low = colour(shade(below));\n"
    "        vec3 high = colour(shade(min(below + 1.0, 255.0)));\n"
    "        out_col = vec4(mix(low, high, value - below), 0.0);\n"
    "    } else if (kind.x < 3.5 && kind.y > 0.5 && tex.y < 192.0) {\n"
    "        out_col = smooth_texels(tex.xy * 4.0, dx, dy);\n"
    "        lit = false;\n"
    "    } else if (kind.x < 2.5) {\n" /* EF_SCENE_TEXTURED (bilinear filtered) */
    "        out_col = filtered_texel(false);\n"
    "    } else if (kind.x < 3.5) {\n" /* EF_SCENE_MASKED (bilinear filtered) */
    "        out_col = filtered_texel(true);\n"
    "    } else if (kind.x < 4.5) {\n" /* EF_SCENE_REMAP */
    "        gl_FragColor = texture2D(blends, vec2((floor(tex.w + 0.5) + 0.5) / 256.0, 0.25));\n"
    "        return;\n"
    "    } else if (kind.x < 5.5) {\n" /* EF_SCENE_BLEND_TEXTURED */
    "        gl_FragColor = texture2D(blends, vec2((texel() + 0.5) / 256.0, 0.75));\n"
    "        return;\n"
    "    } else if (kind.x < 6.5) {\n" /* EF_SCENE_STIPPLE */
    "        out_col = vec4(colour(floor(kind.y + 0.5)) * 0.5, 0.5);\n"
    "        lit = false;\n"
    "    } else {\n"                   /* EF_SCENE_SOFT_POINT (anti-aliased disc/puff) */
    "        float r2 = dot(tex.xy, tex.xy);\n"
    "        float a = smoothstep(1.0, 0.15, r2);\n"
    "        out_col = vec4(colour(floor(kind.y + 0.5)) * a, 1.0 - a);\n"
    "        lit = false;\n"
    "    }\n"
    "    gl_FragColor = shade_and_haze(out_col, dxp, dyp, lit);\n"
    "}\n";

static const char layer_vertex[] =
    "uniform mat4 matrix;\n"
    "attribute vec4 position;\n"
    "varying vec2 at;\n"
    "void main() {\n"
    "    at = vec2(position.x + 1.0, 1.0 - position.y) * 0.5;\n"
    "    gl_Position = matrix * position;\n"
    "}\n";

static const char layer_fragment[] =
    "uniform sampler2D palette;\n"
    "uniform sampler2D indices;\n"
    "uniform float key;\n"
    "uniform vec2 size;\n"
    "varying vec2 at;\n"
    "vec4 fine_texel(vec2 place) {\n"
    "    float index = floor(texture2D(indices, place / size).r * 255.0 + 0.5);\n"
    "    return abs(index - key) < 0.5 ? vec4(0.0, 0.0, 0.0, 1.0)\n"
    "        : vec4(texture2D(palette, vec2((index + 0.5) / 256.0, 0.5)).rgb, 0.0);\n"
    "}\n"
    SMOOTH_SAMPLING
    "void main() {\n"
    "    gl_FragColor = smooth_texels(at * size, STEP_X(at * size), STEP_Y(at * size));\n"
    "}\n";

static const char screen_fragment[] =
    "uniform sampler2D indices;\n"
    "varying vec2 at;\n"
    "void main() {\n"
    "    gl_FragColor = vec4(texture2D(indices, at).rgb, 0.0);\n"
    "}\n";

static const char host_overlay_fragment[] =
    "uniform sampler2D host_overlay;\n"
    "varying vec2 at;\n"
    "void main() {\n"
    "    gl_FragColor = texture2D(host_overlay, at);\n"
    "}\n";

/* Procedural atmospheric sky shader (Rayleigh horizon-to-zenith gradient,
 * Mie solar scattering glow, ground hemisphere haze, and sub-LSB dithering). */
static const char sky_vertex[] =
    "uniform vec4 frustum;\n" /* left, right, top, bottom tangents */
    "attribute vec4 position;\n"
    "varying vec3 eye_ray;\n"
    "void main() {\n"
    "    float u = (position.x + 1.0) * 0.5;\n"
    "    float v = (1.0 - position.y) * 0.5;\n"
    "    eye_ray = vec3(mix(frustum.x, frustum.y, u), mix(frustum.z, frustum.w, v), 1.0);\n"
    "    gl_Position = vec4(position.xy, 0.9999, 1.0);\n"
    "}\n";

static const char sky_fragment[] =
    "uniform mat3 world_from_eye;\n"
    "uniform vec3 horizon_col;\n"
    "uniform vec3 mid_col;\n"
    "uniform vec3 zenith_col;\n"
    "uniform vec3 ground_col;\n"
    "varying vec3 eye_ray;\n"
    "void main() {\n"
    "    vec3 ray = normalize(world_from_eye * eye_ray);\n"
    "    float up = -ray.y;\n"
    "    vec3 col;\n"
    "    if (up >= 0.0) {\n"
    "        float low = exp(-up / 0.075);\n"
    "        float high = 1.0 - exp(-up / 0.42);\n"
    "        col = mix(mix(mid_col, zenith_col, high), horizon_col, low);\n"
    "        vec3 sun_dir = normalize(vec3(0.45, -0.32, 0.83));\n"
    "        float sun_dot = max(dot(ray, sun_dir), 0.0);\n"
    "        float daylight = clamp((horizon_col.r + horizon_col.g + horizon_col.b) * 0.85, 0.0, 1.0);\n"
    "        float mie = pow(sun_dot, 12.0) * 0.22 + pow(sun_dot, 256.0) * 0.55;\n"
    "        float disc = smoothstep(0.9994, 0.99985, sun_dot) * 0.85;\n"
    "        vec3 sun_tint = vec3(1.0, 0.93, 0.82);\n"
    "        col += sun_tint * (mie * (0.45 + 0.55 * low) + disc) * daylight;\n"
    "    } else {\n"
    "        float below = 1.0 - exp(up / 0.045);\n"
    "        col = mix(horizon_col, ground_col, below);\n"
    "    }\n"
    "    float grain = fract(52.9829 * fract(dot(gl_FragCoord.xy, vec2(0.06711, 0.00584)))) - 0.5;\n"
    "    gl_FragColor = vec4(clamp(col + grain / 255.0, 0.0, 1.0), 1.0);\n"
    "}\n";

static GLuint compile_shader(GLenum type, const char *source)
{
    const char *parts[3] = { gl.es ? header_100 : header_330, "", source };
    char version[sizeof(header_330) + 32];
    const char *rest = strchr(parts[0], '\n') + 1;
    GLuint shader = gl.CreateShader(type);
    GLint ok = 0;

    /* #version must stay the first line. */
    snprintf(version, sizeof(version), "%.*s%s", (int)(rest - parts[0]), parts[0],
             type == GL_VERTEX_SHADER ? "#define VERTEX\n" : "");
    parts[0] = version;
    parts[1] = rest;
    gl.ShaderSource(shader, 3, parts, NULL);
    gl.CompileShader(shader);
    gl.GetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048] = "";
        gl.GetShaderInfoLog(shader, sizeof(log), NULL, log);
        fprintf(stderr, "ef2000-modern: shader: %s\n", log);
        return 0;
    }
    return shader;
}

static GLuint link_program(const char *vertex, const char *fragment)
{
    static const struct { const char *name; int unit; } samplers[] = {
        { "palette", UNIT_PALETTE }, { "lookups", UNIT_LOOKUP }, { "pages", UNIT_PAGES },
        { "blends", UNIT_BLEND }, { "indices", UNIT_LAYER },
        { "fine_pages", UNIT_FINE }, { "host_overlay", UNIT_HOST_OVERLAY }
    };
    GLuint vs = compile_shader(GL_VERTEX_SHADER, vertex);
    GLuint fs = vs ? compile_shader(GL_FRAGMENT_SHADER, fragment) : 0;
    GLuint program;
    GLint ok = 0;
    unsigned i;

    if (!fs)
        return 0;
    program = gl.CreateProgram();
    gl.AttachShader(program, vs);
    gl.AttachShader(program, fs);
    gl.BindAttribLocation(program, ATTRIBUTE_POSITION, "position");
    gl.BindAttribLocation(program, ATTRIBUTE_TEXTURE, "texture_position");
    gl.BindAttribLocation(program, ATTRIBUTE_KIND, "kind_value");
    gl.LinkProgram(program);
    gl.DeleteShader(vs);
    gl.DeleteShader(fs);
    gl.GetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048] = "";
        gl.GetProgramInfoLog(program, sizeof(log), NULL, log);
        fprintf(stderr, "ef2000-modern: shader program: %s\n", log);
        return 0;
    }
    gl.UseProgram(program);
    for (i = 0; i < sizeof(samplers) / sizeof(samplers[0]); ++i) {
        GLint location = gl.GetUniformLocation(program, samplers[i].name);
        if (location >= 0)
            gl.Uniform1i(location, samplers[i].unit);
    }
    return program;
}

static GLuint make_texture(enum texture_unit unit)
{
    GLuint texture;

    gl.GenTextures(1, &texture);
    gl.ActiveTexture(GL_TEXTURE0 + unit);
    gl.BindTexture(GL_TEXTURE_2D, texture);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return texture;
}

/* One byte per pixel, read as .r in both versions. */
static void index_image(unsigned width, unsigned height, const void *pixels)
{
    gl.TexImage2D(GL_TEXTURE_2D, 0, gl.es ? GL_LUMINANCE : GL_R8, (GLsizei)width,
                  (GLsizei)height, 0, gl.es ? GL_LUMINANCE : GL_RED, GL_UNSIGNED_BYTE, pixels);
}

int ef_scene_gl_init(void)
{
    static const float quad[] = { -1, -1, 0, 1, 1, -1, 0, 1, -1, 1, 0, 1, 1, 1, 0, 1 };
    unsigned i;

    state.world = link_program(world_vertex, world_fragment);
    state.sky = link_program(sky_vertex, sky_fragment);
    state.layer = link_program(layer_vertex, layer_fragment);
    state.screen = link_program(layer_vertex, screen_fragment);
    state.host_overlay = link_program(layer_vertex, host_overlay_fragment);
    if (!state.world || !state.sky || !state.layer || !state.screen || !state.host_overlay)
        return 0;
    state.world_matrix = gl.GetUniformLocation(state.world, "matrix");
    state.world_from_head = gl.GetUniformLocation(state.world, "world_from_head");
    state.world_horizon = gl.GetUniformLocation(state.world, "horizon_col");
    state.sky_world_from_eye = gl.GetUniformLocation(state.sky, "world_from_eye");
    state.sky_frustum = gl.GetUniformLocation(state.sky, "frustum");
    state.sky_horizon = gl.GetUniformLocation(state.sky, "horizon_col");
    state.sky_mid = gl.GetUniformLocation(state.sky, "mid_col");
    state.sky_zenith = gl.GetUniformLocation(state.sky, "zenith_col");
    state.sky_ground = gl.GetUniformLocation(state.sky, "ground_col");
    state.layer_matrix = gl.GetUniformLocation(state.layer, "matrix");
    state.screen_matrix = gl.GetUniformLocation(state.screen, "matrix");
    state.host_overlay_matrix = gl.GetUniformLocation(state.host_overlay, "matrix");
    state.layer_key = gl.GetUniformLocation(state.layer, "key");
    state.layer_size = gl.GetUniformLocation(state.layer, "size");
    if (gl.GenVertexArrays) {
        gl.GenVertexArrays(1, &state.vertex_array);
        gl.BindVertexArray(state.vertex_array);
    }
    gl.GenBuffers(1, &state.buffer);
    gl.GenBuffers(1, &state.quad);
    gl.BindBuffer(GL_ARRAY_BUFFER, state.quad);
    gl.BufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    state.palette = make_texture(UNIT_PALETTE);
    state.lookup = make_texture(UNIT_LOOKUP);
    index_image(256, 256, NULL);
    state.pages = make_texture(UNIT_PAGES);
    index_image(ATLAS_SIZE, ATLAS_SIZE, NULL);
    state.blend = make_texture(UNIT_BLEND);
    state.fine = make_texture(UNIT_FINE);
    index_image(FINE_PER_ROW * EF_SCENE_FINE_WIDTH,
                EF_SCENE_FINE_PAGES / FINE_PER_ROW * EF_SCENE_FINE_HEIGHT, NULL);
    for (i = 0; i < EF_GL_LAYERS; ++i)
        state.layers[i] = make_texture(UNIT_LAYER);
    state.host_overlay_tex = make_texture(UNIT_HOST_OVERLAY);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    state.palette_changed = 1;
    return gl.GetError() == GL_NO_ERROR;
}

void ef_scene_gl_palette(const uint8_t *palette)
{
    uint8_t colours[256][3];
    unsigned i, k;

    for (i = 0; i < 256u; ++i)
        for (k = 0; k < 3u; ++k) {
            unsigned c = palette[3u * i + k];
            colours[i][k] = (uint8_t)((c << 2) | (c >> 4));
        }
    if (!state.palette_changed && memcmp(colours, state.colours, sizeof(colours)) == 0)
        return;
    memcpy(state.colours, colours, sizeof(colours));
    state.palette_changed = 1;
    gl.ActiveTexture(GL_TEXTURE0 + UNIT_PALETTE);
    gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 256, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, colours);
}

/* A remap table replaces each colour on screen by another. Blending can do
 * that only as c + a * screen, so take the best such fit over the palette. */
static remap_fit fit_remap(const uint8_t table[256])
{
    float from[3] = {0}, to[3] = {0}, cross = 0, square = 0, a;
    remap_fit fit;
    unsigned i, k;

    for (i = 0; i < 256u; ++i)
        for (k = 0; k < 3u; ++k) {
            float x = state.colours[i][k], y = state.colours[table[i]][k];
            from[k] += x / 256.0f;
            to[k] += y / 256.0f;
            cross += x * y;
            square += x * x;
        }
    for (k = 0; k < 3u; ++k) {
        cross -= 256.0f * from[k] * to[k];
        square -= 256.0f * from[k] * from[k];
    }
    a = square > 1.0f ? fminf(fmaxf(cross / square, 0.0f), 1.0f) : 0.0f;
    for (k = 0; k < 3u; ++k)
        fit.rgba[k] = (uint8_t)fminf(fmaxf(to[k] - a * from[k] + 0.5f, 0.0f), 255.0f);
    fit.rgba[3] = (uint8_t)(a * 255.0f + 0.5f);
    return fit;
}

static void update_blends(const ef_scene_frame *frame)
{
    uint8_t remaps[EF_SCENE_MAX_LOOKUPS] = {0};
    int blend_textured = 0;
    unsigned i;

    for (i = 0; i < frame->vertex_count; i += 3u) {
        const ef_scene_vertex *v = &frame->vertices[i];
        if (v->kind == EF_SCENE_REMAP)
            remaps[(unsigned)v->lookup] = 1;
        blend_textured |= v->kind == EF_SCENE_BLEND_TEXTURED;
    }
    for (i = 0; i < frame->lookup_count; ++i)
        if (remaps[i])
            state.fits[0][i] = fit_remap(frame->lookups[i]);
    if (blend_textured && (state.palette_changed ||
                           memcmp(state.blend_table, frame->blend_table,
                                  sizeof(state.blend_table)) != 0)) {
        memcpy(state.blend_table, frame->blend_table, sizeof(state.blend_table));
        for (i = 0; i < 256u; ++i)
            state.fits[1][i] = fit_remap(state.blend_table[i]);
        state.palette_changed = 0;
    }
    gl.ActiveTexture(GL_TEXTURE0 + UNIT_BLEND);
    gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 256, 2, 0, GL_RGBA, GL_UNSIGNED_BYTE, state.fits);
}

static void update_layer(enum ef_gl_layer layer, const uint8_t *pixels, unsigned width,
                         unsigned height)
{
    gl.ActiveTexture(GL_TEXTURE0 + UNIT_LAYER);
    gl.BindTexture(GL_TEXTURE_2D, state.layers[layer]);
    index_image(width, height, pixels);
    state.layer_width[layer] = width;
    state.layer_height[layer] = height;
}

void ef_scene_gl_frame(const ef_scene_frame *frame)
{
    unsigned i;

    gl.BindBuffer(GL_ARRAY_BUFFER, state.buffer);
    gl.BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(frame->vertex_count * sizeof(ef_scene_vertex)),
                  frame->vertices, GL_STREAM_DRAW);
    state.vertices = frame->vertex_count;
    if (frame->lookup_count) {
        gl.ActiveTexture(GL_TEXTURE0 + UNIT_LOOKUP);
        gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, (GLsizei)frame->lookup_count,
                         gl.es ? GL_LUMINANCE : GL_RED, GL_UNSIGNED_BYTE, frame->lookups);
    }
    gl.ActiveTexture(GL_TEXTURE0 + UNIT_PAGES);
    for (i = 0; i < frame->page_count; ++i) {
        if (state.page_address[i] == frame->page_address[i] &&
            memcmp(state.page_texels[i], frame->pages[i], EF_SCENE_PAGE_BYTES) == 0)
            continue;
        state.page_address[i] = frame->page_address[i];
        memcpy(state.page_texels[i], frame->pages[i], EF_SCENE_PAGE_BYTES);
        gl.TexSubImage2D(GL_TEXTURE_2D, 0, (GLint)(i % PAGES_PER_ROW * PAGE_SIZE),
                         (GLint)(i / PAGES_PER_ROW * PAGE_SIZE), PAGE_SIZE, PAGE_SIZE,
                         gl.es ? GL_LUMINANCE : GL_RED, GL_UNSIGNED_BYTE, frame->pages[i]);
    }
    gl.ActiveTexture(GL_TEXTURE0 + UNIT_FINE);
    for (i = 0; i < EF_SCENE_FINE_PAGES; ++i) {
        if (state.fine_version[i] == frame->fine_version[i])
            continue;
        state.fine_version[i] = frame->fine_version[i];
        gl.TexSubImage2D(GL_TEXTURE_2D, 0, (GLint)(i % FINE_PER_ROW * EF_SCENE_FINE_WIDTH),
                         (GLint)(i / FINE_PER_ROW * EF_SCENE_FINE_HEIGHT), EF_SCENE_FINE_WIDTH,
                         EF_SCENE_FINE_HEIGHT, gl.es ? GL_LUMINANCE : GL_RED, GL_UNSIGNED_BYTE,
                         frame->fine_pages[i]);
    }
    update_blends(frame);
    update_layer(EF_GL_BACKGROUND, frame->background, frame->width, frame->height);
    update_layer(EF_GL_OVERLAY, frame->overlay, frame->width * frame->overlay_scale,
                 frame->height * frame->overlay_scale);
}

void ef_scene_gl_screen(const uint8_t *rgb, unsigned width, unsigned height)
{
    gl.ActiveTexture(GL_TEXTURE0 + UNIT_LAYER);
    gl.BindTexture(GL_TEXTURE_2D, state.layers[EF_GL_SCREEN]);
    gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGB, (GLsizei)width, (GLsizei)height, 0, GL_RGB,
                  GL_UNSIGNED_BYTE, rgb);
}

void ef_scene_gl_set_smooth_screen(int smooth)
{
    GLint filter = smooth ? GL_LINEAR : GL_NEAREST;
    gl.ActiveTexture(GL_TEXTURE0 + UNIT_LAYER);
    gl.BindTexture(GL_TEXTURE_2D, state.layers[EF_GL_SCREEN]);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
}

void ef_scene_gl_draw_sky(const float world_from_eye[9],
                          float left, float right, float top, float bottom)
{
    /* Convert row-major 3x3 to column-major for GLSL mat3 (GLES 2.0 requires
     * transpose = GL_FALSE). */
    const float m[9] = {
        world_from_eye[0], world_from_eye[3], world_from_eye[6],
        world_from_eye[1], world_from_eye[4], world_from_eye[7],
        world_from_eye[2], world_from_eye[5], world_from_eye[8]
    };
    const uint8_t *hor = state.colours[0xf0];
    const uint8_t *mid = state.colours[0xf6];
    const uint8_t *zen = state.colours[0xfd];
    const uint8_t *gnd = state.colours[0xe0];

    gl.UseProgram(state.sky);
    gl.UniformMatrix3fv(state.sky_world_from_eye, 1, GL_FALSE, m);
    gl.Uniform4f(state.sky_frustum, left, right, top, bottom);
    gl.Uniform3f(state.sky_horizon, hor[0] / 255.0f, hor[1] / 255.0f, hor[2] / 255.0f);
    gl.Uniform3f(state.sky_mid,     mid[0] / 255.0f, mid[1] / 255.0f, mid[2] / 255.0f);
    gl.Uniform3f(state.sky_zenith,  zen[0] / 255.0f, zen[1] / 255.0f, zen[2] / 255.0f);
    gl.Uniform3f(state.sky_ground,  gnd[0] / 255.0f, gnd[1] / 255.0f, gnd[2] / 255.0f);
    gl.BindBuffer(GL_ARRAY_BUFFER, state.quad);
    gl.VertexAttribPointer(ATTRIBUTE_POSITION, 4, GL_FLOAT, GL_FALSE, 0, NULL);
    gl.EnableVertexAttribArray(ATTRIBUTE_POSITION);
    gl.Disable(GL_BLEND);
    gl.Disable(GL_CULL_FACE);
    gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void ef_scene_gl_draw_world(const float matrix[16], const float world_from_head[9])
{
    const GLsizei stride = sizeof(ef_scene_vertex);
    const uint8_t *hor = state.colours[0xf0];
    const float wfh[9] = {
        world_from_head[0], world_from_head[3], world_from_head[6],
        world_from_head[1], world_from_head[4], world_from_head[7],
        world_from_head[2], world_from_head[5], world_from_head[8]
    };

    if (!state.vertices)
        return;
    gl.UseProgram(state.world);
    gl.UniformMatrix4fv(state.world_matrix, 1, GL_FALSE, matrix);
    gl.UniformMatrix3fv(state.world_from_head, 1, GL_FALSE, wfh);
    gl.Uniform3f(state.world_horizon, hor[0] / 255.0f, hor[1] / 255.0f, hor[2] / 255.0f);
    gl.BindBuffer(GL_ARRAY_BUFFER, state.buffer);
    gl.VertexAttribPointer(ATTRIBUTE_POSITION, 4, GL_FLOAT, GL_FALSE, stride,
                           (const void *)offsetof(ef_scene_vertex, x));
    gl.VertexAttribPointer(ATTRIBUTE_TEXTURE, 4, GL_FLOAT, GL_FALSE, stride,
                           (const void *)offsetof(ef_scene_vertex, u));
    gl.VertexAttribPointer(ATTRIBUTE_KIND, 4, GL_FLOAT, GL_FALSE, stride,
                           (const void *)offsetof(ef_scene_vertex, kind));
    gl.EnableVertexAttribArray(ATTRIBUTE_POSITION);
    gl.EnableVertexAttribArray(ATTRIBUTE_TEXTURE);
    gl.EnableVertexAttribArray(ATTRIBUTE_KIND);
    /* The game drops polygons that appear counterclockwise. */
    gl.FrontFace(GL_CW);
    gl.Enable(GL_CULL_FACE);
    gl.Enable(GL_BLEND);
    gl.BlendFunc(GL_ONE, GL_SRC_ALPHA);
    gl.DrawArrays(GL_TRIANGLES, 0, (GLsizei)state.vertices);
    gl.Disable(GL_BLEND);
    gl.Disable(GL_CULL_FACE);
    gl.DisableVertexAttribArray(ATTRIBUTE_TEXTURE);
    gl.DisableVertexAttribArray(ATTRIBUTE_KIND);
}

void ef_scene_gl_draw_layer(enum ef_gl_layer layer, const float matrix[16])
{
    gl.UseProgram(layer == EF_GL_SCREEN ? state.screen : state.layer);
    gl.UniformMatrix4fv(layer == EF_GL_SCREEN ? state.screen_matrix : state.layer_matrix, 1,
                        GL_FALSE, matrix);
    if (layer != EF_GL_SCREEN) {
        gl.Uniform1f(state.layer_key, layer == EF_GL_OVERLAY ? (float)EF_SCENE_KEY : -1.0f);
        gl.Uniform2f(state.layer_size, (float)state.layer_width[layer],
                     (float)state.layer_height[layer]);
    }
    gl.ActiveTexture(GL_TEXTURE0 + UNIT_LAYER);
    gl.BindTexture(GL_TEXTURE_2D, state.layers[layer]);
    gl.BindBuffer(GL_ARRAY_BUFFER, state.quad);
    gl.VertexAttribPointer(ATTRIBUTE_POSITION, 4, GL_FLOAT, GL_FALSE, 0, NULL);
    gl.EnableVertexAttribArray(ATTRIBUTE_POSITION);
    gl.Enable(GL_BLEND);
    gl.BlendFunc(GL_ONE, GL_SRC_ALPHA);
    gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    gl.Disable(GL_BLEND);
}

void ef_scene_gl_host_overlay(const uint32_t *rgba, unsigned width, unsigned height)
{
    gl.ActiveTexture(GL_TEXTURE0 + UNIT_HOST_OVERLAY);
    gl.BindTexture(GL_TEXTURE_2D, state.host_overlay_tex);
    gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, (GLsizei)width, (GLsizei)height, 0, GL_RGBA,
                  GL_UNSIGNED_BYTE, rgba);
}

void ef_scene_gl_draw_host_overlay(int window_width, int window_height,
                                   unsigned overlay_width, unsigned overlay_height)
{
    float sx = 1.0f, sy = 1.0f;
    if (window_width > 0 && window_height > 0 && overlay_width > 0 && overlay_height > 0) {
        float win_aspect = (float)window_width / (float)window_height;
        float ov_aspect = (float)overlay_width / (float)overlay_height;
        if (win_aspect > ov_aspect)
            sx = ov_aspect / win_aspect;
        else
            sy = win_aspect / ov_aspect;
    }
    const float matrix[16] = {
        sx, 0,  0, 0,
        0,  sy, 0, 0,
        0,  0,  1, 0,
        0,  0,  0, 1
    };
    gl.UseProgram(state.host_overlay);
    gl.UniformMatrix4fv(state.host_overlay_matrix, 1, GL_FALSE, matrix);
    gl.ActiveTexture(GL_TEXTURE0 + UNIT_HOST_OVERLAY);
    gl.BindTexture(GL_TEXTURE_2D, state.host_overlay_tex);
    gl.BindBuffer(GL_ARRAY_BUFFER, state.quad);
    gl.VertexAttribPointer(ATTRIBUTE_POSITION, 4, GL_FLOAT, GL_FALSE, 0, NULL);
    gl.EnableVertexAttribArray(ATTRIBUTE_POSITION);
    gl.Enable(GL_BLEND);
    gl.BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    gl.Disable(GL_BLEND);
}
