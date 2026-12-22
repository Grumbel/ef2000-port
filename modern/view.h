/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#ifndef EF_VIEW_H
#define EF_VIEW_H

/* Where the eyes are and what they see. All axes are the game camera's:
 * right, down, forward. "Seat" is the game's camera, "head" the viewer's
 * head. 3x3 matrices are stored by rows, 4x4 ones by columns for OpenGL. */

typedef struct ef_eye {
    float from_seat[9];
    float position[3];              /* in the seat, metres */
    float left, right, top, bottom; /* tangents; left and top negative */
} ef_eye;

typedef struct ef_layer_rect {
    float left, right, top, bottom; /* tangents seen from the seat */
    float distance;                 /* metres, 0 = infinitely far */
} ef_layer_rect;

extern const float ef_unturned[9];

void ef_matrix_multiply(const float a[9], const float b[9], float out[9]);
void ef_matrix_transpose(const float a[9], float out[9]);
/* Unit quaternion of a pose in OpenXR axes (right, up, backward). */
void ef_matrix_from_openxr(const float q[4], float out[9]);
/* Degrees: turned right, up, clockwise. The result is seat from head. */
void ef_matrix_from_angles(float yaw, float pitch, float roll, float out[9]);
/* The rotation halfway between two. */
void ef_matrix_midway(const float a[9], const float b[9], float out[9]);

/* The tangents around HEAD's forward axis that hold everything the eyes
 * see, with some room for the head to turn before the next frame. */
void ef_view_reach(const ef_eye *eyes, int count, const float head_from_seat[9],
                   float *tan_x, float *tan_y);

/* World vertices, which are in the axes HEAD (from the seat's) and in units
 * of UNITS per metre, to clip space. */
void ef_eye_world_matrix(const ef_eye *eye, const float head[9], float units, float out[16]);
/* The square -1 .. 1 (y up) placed as RECT to clip space. */
void ef_eye_layer_matrix(const ef_eye *eye, const ef_layer_rect *rect, float out[16]);

#endif
