/* UAE.TTP: what is left out, for those who ask: special monitors, genlocks, films, PC cards.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#include "sysconfig.h"
#include "sysdeps.h"
#include "options.h"
#include "memory.h"
#include "custom.h"
#include "xwin.h"
#include "drawing.h"
#include "autoconf.h"
#include "gfxboard.h"
#include "specialmonitors.h"
#include "x86.h"

int avioutput_requested;
extern const TCHAR *specialmonitorconfignames[];
const TCHAR *specialmonitorconfignames[] = { _T("none"), NULL };
bool specialmonitor_autoconfig_init(struct autoconfig_info *) { return false; }
void specialmonitor_store_fmode(int, int, uae_u16) { }
void specialmonitor_data(uae_u16, int) { }
void specialmonitor_update_genlock(void) { }
bool emulate_genlock(struct vidbuffer *, struct vidbuffer *, bool) { return false; }
bool emulate_grayscale(struct vidbuffer *, struct vidbuffer *) { return false; }
bool emulate_specialmonitors(struct vidbuffer *, struct vidbuffer *, bool) { return false; }
void specialmonitor_reset(void) { }
bool specialmonitor_need_genlock(void) { return false; }
bool specialmonitor_a2024_active(void) { return false; }
bool specialmonitor_uses_control_lines(void) { return false; }
bool specialmonitor_linebased(void) { return false; }
void gfxboard_vsync_handler(bool, bool) { }
int is_x86_cpu(struct uae_prefs *) { return 0; }
