/* UAE.TTP: MiNT programs have no threads. What asks for one is told that there is none, and does without or stays switched off.
 * Those that only take turns with the program are in turns.cpp.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#include "sysconfig.h"
#include "sysdeps.h"
#include "threaddep/thread.h"
#include "uae.h"
#include "turns.h"
#include <stdlib.h>

bool is_mainthread(void)
{
    return true;
}

uae_atomic atomic_and(volatile uae_atomic *p, uae_u32 v)
{
    uae_atomic old = *p;
    *p = old & v;
    return old;
}

uae_atomic atomic_or(volatile uae_atomic *p, uae_u32 v)
{
    uae_atomic old = *p;
    *p = old | v;
    return old;
}

uae_atomic atomic_inc(volatile uae_atomic *p)
{
    return *p += 1;
}

uae_atomic atomic_dec(volatile uae_atomic *p)
{
    return *p -= 1;
}

uae_u32 atomic_bit_test_and_reset(volatile uae_atomic *p, uae_u32 v)
{
    uae_atomic mask = (uae_atomic)1 << v, old = *p;
    *p = old & ~mask;
    return (old & mask) != 0;
}

void uae_sem_init(uae_sem_t *s, int manual_reset, int initial_state)
{
    if (!*s)
    {
        *s = (uae_sem_t)calloc(1, sizeof **s);
        if (!*s)
        {
            abort();
        }
    }
    (*s)->manual_reset = manual_reset;
    (*s)->signaled = initial_state;
}

void uae_sem_destroy(uae_sem_t *s)
{
    free(*s);
    *s = NULL;
}

void uae_sem_post(uae_sem_t *s)
{
    if (*s)
    {
        (*s)->signaled = 1;
    }
}

void uae_sem_unpost(uae_sem_t *s)
{
    if (*s)
    {
        (*s)->signaled = 0;
    }
}

int uae_sem_trywait(uae_sem_t *s)               /* 0: it was there */
{
    if (!*s || !(*s)->signaled)
    {
        return -1;
    }
    if (!(*s)->manual_reset)
    {
        (*s)->signaled = 0;
    }
    return 0;
}

int uae_sem_trywait_delay(uae_sem_t *s, int)    /* nobody else could signal it meanwhile */
{
    return uae_sem_trywait(s);
}

void uae_sem_wait(uae_sem_t *s)
{
    if (*s && !(*s)->signaled)
    {
        turns_wait(s);
    }
    uae_sem_trywait(s);
}

int uae_start_thread(const TCHAR *name, uae_thread_function, void *, uae_thread_id *thread)
{
    write_log(_T("no thread for %s\n"), name ? name : _T("?"));
    if (thread)
    {
        *thread = BAD_THREAD;
    }
    return 0;
}

int uae_start_thread_fast(uae_thread_function f, void *arg, uae_thread_id *thread)     /* only traps.cpp: these take turns */
{
    return turns_start(f, arg, thread) || uae_start_thread(NULL, f, arg, thread);
}

void uae_end_thread(uae_thread_id *)
{
}

void uae_set_thread_priority(uae_thread_id *, int)
{
}

uae_thread_id uae_thread_get_id(void)
{
    return 1;
}
bool is_dsp_installed;
uae_thread_id cpu_thread_tid;
volatile int bsd_int_requested;                 /* no bsdsocket.library */
void bsdsock_fake_int_handler(void)
{
}

/* before anything else runs: the chips draw in line, not in a thread of their own */
extern int multithread_enabled;
static struct IN_LINE { IN_LINE() { multithread_enabled = 0; } } in_line;
