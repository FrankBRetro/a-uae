/* UAE.TTP: the time and pauses. SpriNT has no Tgettimeofday(), and without it MiNTLib's gettimeofday() can jump back,
 * so this is the system's counter: 200 a second, which never does.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#ifdef __MINT__
#include <mint/osbind.h>
#include <mint/mintbind.h>
#include <time.h>

static long counter(void)
{
    return *(volatile long *)0x4ba;
}

int mint_clock_gettime(int, struct timespec *t)
{
    static unsigned long last, high;
    unsigned long now = (unsigned long)Supexec(counter);
    if (now < last)                             /* after 248 days */
    {
        high += 0x80000000UL / 100;             /* about right is enough */
    }
    last = now;
    t->tv_sec = (time_t)(high + now / 200);
    t->tv_nsec = (long)(now % 200) * 5000000L;
    return 0;
}

/* the kernel wakes us at a tick: 5 ms or more. Others run meanwhile */
int mint_nanosleep(const struct timespec *t, struct timespec *left)
{
    unsigned long ms = (unsigned long)t->tv_sec * 1000 + (unsigned long)t->tv_nsec / 1000000;
    if (ms < 1)
    {
        ms = 1;                                 /* 0 would be for ever */
    }
    if (ms > 60000UL)
    {
        ms = 60000UL;
    }
    Fselect((unsigned short)ms, 0L, 0L, 0L);
    if (left)
    {
        left->tv_sec = 0;
        left->tv_nsec = 0;
    }
    return 0;
}
#endif
