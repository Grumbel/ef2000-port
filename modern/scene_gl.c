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

#define NEAR_DEPTH 1.0f /* world units */

#define PAGES_PER_ROW 8
#define PAGE_SIZE 256
#define ATLAS_SIZE (PAGES_PER_ROW * PAGE_SIZE)

enum texture_unit { UNIT_PALETTE, UNIT_LOOKUP, UNIT_PAGES, UNIT_BLEND, UNIT_LAYER, UNITS };
enum attribute { ATTRIBUTE_POSITION, ATTRIBUTE_TEXTURE, ATTRIBUTE_KIND };

typedef struct remap_fit { uint8_t rgba[4]; } remap_fit;

static struct {
    GLuint world, layer, screen;
    GLint world_matrix, layer_key;
    GLuint buffer, quad, vertex_array;
    GLuint palette, lookup, pages, blend, layers[EF_GL_LAYERS];
    unsigned vertices;
    uint8_t colours[256][3]; /* 8 bits per channel */
    int palette_changed;
    uint32_t page_address[EF_SCENE_MAX_PAGES];
    uint8_t page_texels[EF_SCENE_MAX_PAGES][EF_SCENE_PAGE_BYTES];
    uint8_t blend_table[256][256];
    remap_fit fits[2][256]; /* by lookup, by texel of the blend table */
} state;

/* The two shading languages differ in names only. */
static const char header_330[] =
    "#version 330 core\n"
    "#ifdef VERTEX\n#define attribute in\n#define varying out\n"
    "#else\n#define varying in\nout vec4 fragment;\n#define gl_FragColor fragment\n#endif\n"
    "#define texture2D texture\n";
static const char header_100[] =
    "#version 100\n"
    "#ifndef VERTEX\n#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n"
    "#else\nprecision mediump float;\n#endif\n#endif\n";

static const char world_vertex[] =
    "uniform mat4 matrix;\n"
    "attribute vec3 position;\n"
    "attribute vec4 texture_position;\n" /* u, v, page, lookup */
    "attribute vec2 kind_value;\n"
    "varying vec4 tex;\n"
    "varying vec2 kind;\n"
    "void main() {\n"
    "    tex = texture_position;\n"
    "    kind = kind_value;\n"
    "    gl_Position = matrix * vec4(position, 1.0);\n"
    "}\n";

static const char world_fragment[] =
    "uniform sampler2D palette;\n"
    "uniform sampler2D lookups;\n"
    "uniform sampler2D pages;\n"
    "uniform sampler2D blends;\n"
    "varying vec4 tex;\n"
    "varying vec2 kind;\n"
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
    "    vec2 at = floor(mod(tex.xy, 256.0));\n"
    "    return byte_at(pages, (cell + (at + 0.5) / 256.0) / 8.0);\n"
    "}\n"
    "void main() {\n"
    "    if (kind.x < 0.5) {\n"        /* EF_SCENE_SOLID */
    "        gl_FragColor = vec4(colour(floor(kind.y + 0.5)), 0.0);\n"
    "    } else if (kind.x < 1.5) {\n" /* EF_SCENE_SHADED, blended between steps */
    "        float value = clamp(kind.y, 0.0, 255.0);\n"
    "        float below = floor(value);\n"
    "        vec3 low = colour(shade(below));\n"
    "        vec3 high = colour(shade(min(below + 1.0, 255.0)));\n"
    "        gl_FragColor = vec4(mix(low, high, value - below), 0.0);\n"
    "    } else if (kind.x < 2.5) {\n" /* EF_SCENE_TEXTURED */
    "        gl_FragColor = vec4(colour(shade(texel())), 0.0);\n"
    "    } else if (kind.x < 3.5) {\n" /* EF_SCENE_MASKED */
    "        float index = texel();\n"
    "        gl_FragColor = index < 0.5 ? vec4(0.0, 0.0, 0.0, 1.0)\n"
    "                                   : vec4(colour(shade(index)), 0.0);\n"
    "    } else if (kind.x < 4.5) {\n" /* EF_SCENE_REMAP */
    "        gl_FragColor = texture2D(blends, vec2((floor(tex.w + 0.5) + 0.5) / 256.0, 0.25));\n"
    "    } else if (kind.x < 5.5) {\n" /* EF_SCENE_BLEND_TEXTURED */
    "        gl_FragColor = texture2D(blends, vec2((texel() + 0.5) / 256.0, 0.75));\n"
    "    } else {\n"                   /* EF_SCENE_STIPPLE */
    "        gl_FragColor = vec4(colour(floor(kind.y + 0.5)) * 0.5, 0.5);\n"
    "    }\n"
    "}\n";

static const char layer_vertex[] =
    "attribute vec3 position;\n"
    "varying vec2 at;\n"
    "void main() {\n"
    "    at = vec2(position.x + 1.0, 1.0 - position.y) * 0.5;\n"
    "    gl_Position = vec4(position, 1.0);\n"
    "}\n";

static const char layer_fragment[] =
    "uniform sampler2D palette;\n"
    "uniform sampler2D indices;\n"
    "uniform float key;\n"
    "varying vec2 at;\n"
    "void main() {\n"
    "    float index = floor(texture2D(indices, at).r * 255.0 + 0.5);\n"
    "    if (abs(index - key) < 0.5)\n"
    "        discard;\n"
    "    gl_FragColor = vec4(texture2D(palette, vec2((index + 0.5) / 256.0, 0.5)).rgb, 0.0);\n"
    "}\n";

static const char screen_fragment[] =
    "uniform sampler2D indices;\n"
    "varying vec2 at;\n"
    "void main() {\n"
    "    gl_FragColor = vec4(texture2D(indices, at).rgb, 0.0);\n"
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
        { "blends", UNIT_BLEND }, { "indices", UNIT_LAYER }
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
    static const float quad[] = { -1, -1, 0, 1, -1, 0, -1, 1, 0, 1, 1, 0 };
    unsigned i;

    state.world = link_program(world_vertex, world_fragment);
    state.layer = link_program(layer_vertex, layer_fragment);
    state.screen = link_program(layer_vertex, screen_fragment);
    if (!state.world || !state.layer || !state.screen)
        return 0;
    state.world_matrix = gl.GetUniformLocation(state.world, "matrix");
    state.layer_key = gl.GetUniformLocation(state.layer, "key");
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
    for (i = 0; i < EF_GL_LAYERS; ++i)
        state.layers[i] = make_texture(UNIT_LAYER);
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
    update_blends(frame);
    update_layer(EF_GL_BACKGROUND, frame->background, frame->width, frame->height);
    update_layer(EF_GL_OVERLAY, frame->overlay, frame->width, frame->height);
}

void ef_scene_gl_screen(const uint8_t *rgb, unsigned width, unsigned height)
{
    gl.ActiveTexture(GL_TEXTURE0 + UNIT_LAYER);
    gl.BindTexture(GL_TEXTURE_2D, state.layers[EF_GL_SCREEN]);
    gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGB, (GLsizei)width, (GLsizei)height, 0, GL_RGB,
                  GL_UNSIGNED_BYTE, rgb);
}

void ef_scene_gl_game_projection(const ef_scene_frame *frame, float matrix[16])
{
    float width = (float)frame->width, height = (float)frame->height;

    memset(matrix, 0, 16 * sizeof(matrix[0]));
    matrix[0] = 2.0f * frame->focal_x / width;
    matrix[5] = -2.0f * frame->focal_y / height;
    /* Pixel centres: the game's pixel n covers n .. n + 1 here. */
    matrix[8] = 2.0f * (frame->centre_x + 0.5f) / width - 1.0f;
    matrix[9] = 1.0f - 2.0f * (frame->centre_y + 0.5f) / height;
    /* z = w - 2 * near: clips at the near depth, never at a far one. */
    matrix[10] = 1.0f;
    matrix[14] = -2.0f * NEAR_DEPTH;
    matrix[11] = 1.0f;
}

void ef_scene_gl_draw_world(const float matrix[16])
{
    const GLsizei stride = sizeof(ef_scene_vertex);

    if (!state.vertices)
        return;
    gl.UseProgram(state.world);
    gl.UniformMatrix4fv(state.world_matrix, 1, GL_FALSE, matrix);
    gl.BindBuffer(GL_ARRAY_BUFFER, state.buffer);
    gl.VertexAttribPointer(ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, stride,
                           (const void *)offsetof(ef_scene_vertex, x));
    gl.VertexAttribPointer(ATTRIBUTE_TEXTURE, 4, GL_FLOAT, GL_FALSE, stride,
                           (const void *)offsetof(ef_scene_vertex, u));
    gl.VertexAttribPointer(ATTRIBUTE_KIND, 2, GL_FLOAT, GL_FALSE, stride,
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

void ef_scene_gl_draw_layer(enum ef_gl_layer layer)
{
    gl.UseProgram(layer == EF_GL_SCREEN ? state.screen : state.layer);
    if (layer != EF_GL_SCREEN)
        gl.Uniform1f(state.layer_key, layer == EF_GL_OVERLAY ? (float)EF_SCENE_KEY : -1.0f);
    gl.ActiveTexture(GL_TEXTURE0 + UNIT_LAYER);
    gl.BindTexture(GL_TEXTURE_2D, state.layers[layer]);
    gl.BindBuffer(GL_ARRAY_BUFFER, state.quad);
    gl.VertexAttribPointer(ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    gl.EnableVertexAttribArray(ATTRIBUTE_POSITION);
    gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}
