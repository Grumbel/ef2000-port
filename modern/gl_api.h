/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#ifndef EF_GL_API_H
#define EF_GL_API_H

/* The functions and constants that OpenGL ES 2.0 and OpenGL 3.3 core have
 * in common, loaded through SDL, and a few of 3.3 for the headset. */

#define GL_GLEXT_PROTOTYPES /* for the types only; nothing links to them */
#include <SDL3/SDL_opengl.h>

#define EF_GL_FUNCTIONS(X) \
    X(ActiveTexture) \
    X(AttachShader) \
    X(BindAttribLocation) \
    X(BindBuffer) \
    X(BindTexture) \
    X(BlendFunc) \
    X(BufferData) \
    X(Clear) \
    X(ClearColor) \
    X(CompileShader) \
    X(CreateProgram) \
    X(CreateShader) \
    X(DeleteShader) \
    X(DeleteTextures) \
    X(Disable) \
    X(DisableVertexAttribArray) \
    X(DrawArrays) \
    X(Enable) \
    X(EnableVertexAttribArray) \
    X(FrontFace) \
    X(GenBuffers) \
    X(GenTextures) \
    X(GetError) \
    X(GetProgramInfoLog) \
    X(GetProgramiv) \
    X(GetShaderInfoLog) \
    X(GetShaderiv) \
    X(GetString) \
    X(GetUniformLocation) \
    X(LinkProgram) \
    X(PixelStorei) \
    X(Scissor) \
    X(ShaderSource) \
    X(TexImage2D) \
    X(TexParameteri) \
    X(TexSubImage2D) \
    X(Uniform1f) \
    X(Uniform1i) \
    X(Uniform2f) \
    X(Uniform3f) \
    X(Uniform4f) \
    X(UniformMatrix3fv) \
    X(UniformMatrix4fv) \
    X(UseProgram) \
    X(VertexAttribPointer) \
    X(Viewport)

/* NULL on ES 2. */
#define EF_GL3_FUNCTIONS(X) \
    X(BindFramebuffer) \
    X(BindRenderbuffer) \
    X(BindVertexArray) \
    X(BlitFramebuffer) \
    X(CheckFramebufferStatus) \
    X(DeleteFramebuffers) \
    X(DeleteRenderbuffers) \
    X(FramebufferRenderbuffer) \
    X(FramebufferTexture2D) \
    X(GenFramebuffers) \
    X(GenRenderbuffers) \
    X(GenVertexArrays) \
    X(GetIntegerv) \
    X(RenderbufferStorageMultisample)

typedef struct ef_gl_api {
#define X(name) __typeof__(gl##name) *name;
    EF_GL_FUNCTIONS(X)
    EF_GL3_FUNCTIONS(X)
#undef X
    int es;
} ef_gl_api;

extern ef_gl_api gl;

/* Load from the current context. 0 with SDL_GetError() set on failure. */
int ef_gl_load(int es);

#endif
