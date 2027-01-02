/* UAE.TTP: memory as MiNT has it: it is there, or it is not. No address space is kept free for a JIT.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#include "sysconfig.h"
#include "sysdeps.h"
#include "options.h"
#include "memory.h"
#include "uae/vm.h"
#include "od-generic/mman_host.h"
#include <stdlib.h>
#include <string.h>

#ifndef __MINT__
#include <sys/mman.h>
#endif

void *uae_vm_alloc(size_t size, int, int)
{
#ifdef __MINT__
    return calloc(1, size);
#else                                           /* fpp_native.cpp writes machine code for an Intel's FPU into it */
#if defined(__x86_64__) || defined(__i386__)
    enum { ALLOWED = PROT_READ | PROT_WRITE | PROT_EXEC };
#else
    enum { ALLOWED = PROT_READ | PROT_WRITE };
#endif
    void *p = mmap(NULL, size, ALLOWED, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    return p == MAP_FAILED ? NULL : p;
#endif
}

bool uae_vm_protect(void *, size_t, int)
{
    return true;
}

bool uae_vm_free(void *address, size_t size)
{
#ifdef __MINT__
    free(address);
#else
    if (munmap(address, size))
    {
        free(address);
    }
#endif
    return true;
}

enum { ALL = 32 * 1024 * 1024 };

void *uae_vm_reserve(size_t size, int)          /* the 16 MB that a 68000 can reach, in one piece */
{
    return size <= ALL ? calloc(1, size) : NULL;
}

void host_mman_get_memory(uae_u64 *phys, uae_u64 *total, bool *os_64bit)
{
    *phys = *total = 16 * 1024 * 1024;          /* what the Amiga may have of it */
    *os_64bit = false;
}

void mman_set_barriers(bool)
{
}

void *uae_vm_reserve_fixed(void *, size_t, int)
{
    return NULL;
}

void *uae_vm_commit(void *address, size_t, int)
{
    return address;
}

bool uae_vm_decommit(void *address, size_t size)
{
    memset(address, 0, size);
    return true;
}

int uae_vm_page_size(void)
{
    return 8192;
}

void uae_vm_jit_write_protect(bool)
{
}
