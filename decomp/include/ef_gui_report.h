/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_GUI_REPORT_H
#define EF_GUI_REPORT_H

#include "ef_abi.h"
#include "ef_globals.h"

/* Error reports of the GUI definition reader go through the cdecl hook
 * g_gui_error_hook (0x132a74) with a printf format and its arguments.
 * The native build has no printf hook yet: any report stops there. */
#ifdef EF_DECOMP_NATIVE
#define GUI_REPORT0(format) guest_callptr1_x(g_gui_error_hook, (format))
#define GUI_REPORT1(format, a) guest_callptr1_x(g_gui_error_hook, (format))
#define GUI_REPORT2(format, a, b) guest_callptr1_x(g_gui_error_hook, (format))
#define GUI_REPORT3(format, a, b, c) guest_callptr1_x(g_gui_error_hook, (format))
#define GUI_REPORT4(format, a, b, c, d) guest_callptr1_x(g_gui_error_hook, (format))
#else
typedef void (EF_CDECL *gui_report_hook)(ef_addr32 format, ...);
#define GUI_REPORT_HOOK ((gui_report_hook)(uintptr_t)g_gui_error_hook)
#define GUI_REPORT0(format) GUI_REPORT_HOOK((format))
#define GUI_REPORT1(format, a) GUI_REPORT_HOOK((format), (a))
#define GUI_REPORT2(format, a, b) GUI_REPORT_HOOK((format), (a), (b))
#define GUI_REPORT3(format, a, b, c) GUI_REPORT_HOOK((format), (a), (b), (c))
#define GUI_REPORT4(format, a, b, c, d) \
    GUI_REPORT_HOOK((format), (a), (b), (c), (d))
#endif

#endif
