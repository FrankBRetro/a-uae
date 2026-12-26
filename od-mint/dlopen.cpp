/* UAE.TTP: there are no plug-ins. Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#include "sysconfig.h"
#include "sysdeps.h"
#include "uae/dlopen.h"
#include "target_dlopen.h"

UAE_DLHANDLE uae_dlopen(const TCHAR *)
{
    return NULL;
}

void *uae_dlsym(UAE_DLHANDLE, const char *)
{
    return NULL;
}

void uae_dlclose(UAE_DLHANDLE)
{
}

bool uae_dlpath(UAE_DLHANDLE, TCHAR *, int)
{
    return false;
}

bool target_dlopen_plugin(const TCHAR *, TCHAR *, size_t, UAE_DLHANDLE *)
{
    return false;
}
