/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#include "view.h"

#include <math.h>
#include <string.h>

#define NEAR_METRES 0.05f
#define REACH_MARGIN 1.15f
#define REACH_LIMIT  5.0f

const float ef_unturned[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };

void ef_matrix_multiply(const float a[9], const float b[9], float out[9])
{
    float r[9];
    int i, k;

    for (i = 0; i < 3; ++i)
        for (k = 0; k < 3; ++k)
            r[3 * i + k] = a[3 * i] * b[k] + a[3 * i + 1] * b[3 + k] + a[3 * i + 2] * b[6 + k];
    memcpy(out, r, sizeof(r));
}

void ef_matrix_transpose(const float a[9], float out[9])
{
    float r[9] = { a[0], a[3], a[6], a[1], a[4], a[7], a[2], a[5], a[8] };
    memcpy(out, r, sizeof(r));
}

void ef_matrix_from_openxr(const float q[4], float out[9])
{
    /* Down is -up and forward is -backward. */
    float x = q[0], y = -q[1], z = -q[2], w = q[3];
    float n = sqrtf(x * x + y * y + z * z + w * w);

    if (n < 1e-6f) {
        memcpy(out, ef_unturned, 9 * sizeof(float));
        return;
    }
    x /= n;
    y /= n;
    z /= n;
    w /= n;
    out[0] = 1 - 2 * (y * y + z * z);
    out[1] = 2 * (x * y - z * w);
    out[2] = 2 * (x * z + y * w);
    out[3] = 2 * (x * y + z * w);
    out[4] = 1 - 2 * (x * x + z * z);
    out[5] = 2 * (y * z - x * w);
    out[6] = 2 * (x * z - y * w);
    out[7] = 2 * (y * z + x * w);
    out[8] = 1 - 2 * (x * x + y * y);
}

void ef_matrix_from_angles(float yaw, float pitch, float roll, float out[9])
{
    const float degree = 3.14159265f / 180.0f;
    float cy = cosf(yaw * degree), sy = sinf(yaw * degree);
    float cp = cosf(pitch * degree), sp = sinf(pitch * degree);
    float cr = cosf(roll * degree), sr = sinf(roll * degree);
    float turn[9] = { cy, 0, sy, 0, 1, 0, -sy, 0, cy };
    float raise[9] = { 1, 0, 0, 0, cp, -sp, 0, sp, cp };
    float lean[9] = { cr, -sr, 0, sr, cr, 0, 0, 0, 1 };

    ef_matrix_multiply(turn, raise, out);
    ef_matrix_multiply(out, lean, out);
}

static float normalize(float v[3])
{
    float n = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    int i;

    for (i = 0; i < 3 && n > 0; ++i)
        v[i] /= n;
    return n;
}

void ef_matrix_midway(const float a[9], const float b[9], float out[9])
{
    /* Add the forward and down axes (columns), then straighten them. */
    float z[3] = { a[2] + b[2], a[5] + b[5], a[8] + b[8] };
    float y[3] = { a[1] + b[1], a[4] + b[4], a[7] + b[7] };
    float along;
    int i;

    if (normalize(z) < 1e-6f) {
        memcpy(out, a, 9 * sizeof(float));
        return;
    }
    along = y[0] * z[0] + y[1] * z[1] + y[2] * z[2];
    for (i = 0; i < 3; ++i)
        y[i] -= along * z[i];
    normalize(y);
    out[0] = y[1] * z[2] - y[2] * z[1];
    out[3] = y[2] * z[0] - y[0] * z[2];
    out[6] = y[0] * z[1] - y[1] * z[0];
    for (i = 0; i < 3; ++i) {
        out[3 * i + 1] = y[i];
        out[3 * i + 2] = z[i];
    }
}

void ef_view_reach(const ef_eye *eyes, int count, const float head_from_seat[9],
                   float *tan_x, float *tan_y)
{
    int i, k;

    *tan_x = *tan_y = 0;
    for (i = 0; i < count; ++i) {
        float seat_from_eye[9], m[9];

        ef_matrix_transpose(eyes[i].from_seat, seat_from_eye);
        ef_matrix_multiply(head_from_seat, seat_from_eye, m);
        for (k = 0; k < 4; ++k) {
            float x = k & 1 ? eyes[i].right : eyes[i].left;
            float y = k & 2 ? eyes[i].bottom : eyes[i].top;
            float depth = fmaxf(m[6] * x + m[7] * y + m[8], 0.1f);

            *tan_x = fmaxf(*tan_x, fabsf(m[0] * x + m[1] * y + m[2]) / depth);
            *tan_y = fmaxf(*tan_y, fabsf(m[3] * x + m[4] * y + m[5]) / depth);
        }
    }
    *tan_x = fminf(*tan_x * REACH_MARGIN, REACH_LIMIT);
    *tan_y = fminf(*tan_y * REACH_MARGIN, REACH_LIMIT);
}

/* PROJECTION * (rows R, column T), T in the units of the vertices. */
static void eye_matrix(const ef_eye *eye, const float r[9], const float t[3], float near_depth,
                       float out[16])
{
    float sx = 2 / (eye->right - eye->left), sy = -2 / (eye->bottom - eye->top);
    float ox = -(eye->right + eye->left) / (eye->right - eye->left);
    float oy = (eye->bottom + eye->top) / (eye->bottom - eye->top);
    int k;

    for (k = 0; k < 4; ++k) {
        float x = k < 3 ? r[k] : t[0], y = k < 3 ? r[3 + k] : t[1], z = k < 3 ? r[6 + k] : t[2];

        out[4 * k] = sx * x + ox * z;
        out[4 * k + 1] = sy * y + oy * z;
        /* Clips at the near depth and never at a far one. */
        out[4 * k + 2] = 0.999f * z - (k == 3 ? 2 * near_depth : 0);
        out[4 * k + 3] = z;
    }
}

static void eye_translation(const ef_eye *eye, float units, float t[3])
{
    const float *r = eye->from_seat, *p = eye->position;
    int i;

    for (i = 0; i < 3; ++i)
        t[i] = -units * (r[3 * i] * p[0] + r[3 * i + 1] * p[1] + r[3 * i + 2] * p[2]);
}

void ef_eye_world_matrix(const ef_eye *eye, const float head[9], float units, float out[16])
{
    float seat_from_head[9], r[9], t[3];

    ef_matrix_transpose(head, seat_from_head);
    ef_matrix_multiply(eye->from_seat, seat_from_head, r);
    eye_translation(eye, units, t);
    eye_matrix(eye, r, t, NEAR_METRES * units, out);
}

void ef_eye_layer_matrix(const ef_eye *eye, const ef_layer_rect *rect, float out[16])
{
    const float *e = eye->from_seat;
    float cx = (rect->right + rect->left) / 2, cy = (rect->bottom + rect->top) / 2;
    float hx = (rect->right - rect->left) / 2, hy = (rect->bottom - rect->top) / 2;
    float d = rect->distance > 0 ? rect->distance : 1, r[9], t[3] = { 0, 0, 0 };
    int i;

    if (rect->distance > 0)
        eye_translation(eye, 1, t);
    for (i = 0; i < 3; ++i) {
        r[3 * i] = d * hx * e[3 * i];
        r[3 * i + 1] = -d * hy * e[3 * i + 1];
        r[3 * i + 2] = 0;
        t[i] += d * (cx * e[3 * i] + cy * e[3 * i + 1] + e[3 * i + 2]);
    }
    eye_matrix(eye, r, t, NEAR_METRES, out);
}
