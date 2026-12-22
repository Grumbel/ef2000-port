/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#ifndef EF_VR_H
#define EF_VR_H

#include "view.h"

/* An OpenXR session on the window's current OpenGL 3.3 context. */

/* 0 and a message on stderr without a runtime or a headset. */
int ef_vr_open(int samples);
/* While the OpenGL context still exists. */
void ef_vr_close(void);

enum ef_vr_step {
    EF_VR_IDLE,  /* no session is running: draw the window as usual */
    EF_VR_SKIP,  /* the headset does not show us now */
    EF_VR_RENDER /* draw both eyes, then ef_vr_end */
};

/* The session runs, but the headset does not want a frame yet. */
int ef_vr_waiting(void);
/* Begin the headset's frame and locate the eyes for it. Only when not
 * ef_vr_waiting. */
enum ef_vr_step ef_vr_begin(ef_eye eyes[2]);
void ef_vr_begin_eye(int eye); /* binds its framebuffer and viewport */
void ef_vr_end_eye(int eye);
void ef_vr_end(void);
/* The left eye's picture into the window. */
void ef_vr_mirror(int width, int height);

/* Look straight ahead from here on. */
void ef_vr_recentre(void);
int ef_vr_exit_requested(void);

#endif
