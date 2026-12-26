/* UAE.TTP: the size of the stack. MiNTLib gives 64 KB, and WinUAE has buffers as big as that among its local variables.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#ifdef __MINT__
extern "C"
{
extern long _stksize;
long _stksize = 1024 * 1024L;
}
#endif
