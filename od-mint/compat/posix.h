/* UAE.TTP: what WinUAE's files for Unix want and MiNTLib or the compiler for the Atari doesn't have.
 * Put before each file of winuae/od-unix (see the Makefile).
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef UAE_OD_MINT_POSIX_H
#define UAE_OD_MINT_POSIX_H
#ifdef __MINT__
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ioctl.h>

#ifndef O_CLOEXEC
#define O_CLOEXEC 0                 /* we start no programs */
#endif
#ifndef TIOCMSET
#define TIOCMSET TIOCMGET           /* MiNT can't set these lines this way: asking for them again does no harm */
#endif

/* read and write at a place in a file. The place of the file moves, which nobody here looks at */
static inline ssize_t mint_pread(int fd, void *to, size_t len, off_t at)
{
    return lseek(fd, at, SEEK_SET) < 0 ? -1 : read(fd, to, len);
}

static inline ssize_t mint_pwrite(int fd, const void *from, size_t len, off_t at)
{
    return lseek(fd, at, SEEK_SET) < 0 ? -1 : write(fd, from, len);
}
#define pread mint_pread
#define pwrite mint_pwrite

/* od-mint/clock.cpp */
#include <time.h>
#ifndef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC 1
#endif
int mint_clock_gettime(int which, struct timespec *t);
int mint_nanosleep(const struct timespec *t, struct timespec *left);
#define clock_gettime mint_clock_gettime
#define nanosleep mint_nanosleep
#endif

/* The compiler for the Atari has no std::mutex and no std::condition_variable, because it knows of no threads.
 * We have one flow of control, so nothing ever has to wait. When the kernel has threads, this and
 * threaddep/thread.h with threads.cpp are the places to put them in. */
#ifdef __cplusplus
#include <mutex>
#if defined(__GLIBCXX__) && !defined(_GLIBCXX_HAS_GTHREADS)
namespace std
{
    class mutex
    {
    public:
        void lock()
        {
        }
        bool try_lock()
        {
            return true;
        }
        void unlock()
        {
        }
    };

    class condition_variable
    {
    public:
        void notify_one()
        {
        }
        void notify_all()
        {
        }
        template <class Lock, class Ready> void wait(Lock &, Ready)
        {
        }
    };
}
#endif
#endif
#endif
