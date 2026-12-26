/* UAE.TTP: what WinUAE is built with for MiNT. Found before od-unix/sysconfig.h, which it takes over with less in it.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef UAE_OD_MINT_SYSCONFIG_H
#define UAE_OD_MINT_SYSCONFIG_H
#ifdef __MINT__
#define WORDS_BIGENDIAN 1                      /* before all others: the memory access of the Amiga depends on it */
#endif
#include "../winuae/od-unix/sysconfig.h"

/* one flow of control: MiNT programs have no threads. SUPPORT_THREADS stays, for the messages between the Amiga and drives that are folders */
#define UAE_ONE_FLOW 1                         /* our patches: drives do their work at once, waits sleep */
#undef WITH_THREADED_CPU
#undef UAE_FILESYS_THREADS
/* what nobody needs for an Amiga in a window */
#undef GDBSERVER

#ifdef __cplusplus
#include "../winuae/include/sysdeps.h"
#include "threaddep/thread.h"
extern uae_thread_id cpu_thread_tid;            /* newcpu.cpp, too */
extern bool is_dsp_installed;                  /* a2091.cpp asks */
#endif

#ifdef __MINT__
#undef HAVE_SYS_MMAN_H
#endif
#endif
