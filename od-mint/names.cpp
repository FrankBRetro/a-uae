/* UAE.TTP: may there be files beside others, as NAME.EXT.uaem or NAME.EXT.geo? Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later
 *
 * On a drive that cuts names down to 8 and 3 letters, NAME.EXT.uaem is NAME.EXT itself: a hard disk would be read as a list of its own sizes, and
 * what tidies up after a file would delete that file. */
#include "sysconfig.h"
#include "sysdeps.h"
#ifdef __MINT__
#include <mint/mintbind.h>
#endif

bool side_files(const char *path)
{
#ifdef __MINT__
    enum { DP_TRUNC_ = 5, CUT_TO_8_3 = 2 };
    char d[4] = "A:\\";
    long how;
    if (!strncasecmp(path, "/dev/", 5) && path[5] && (path[6] == '/' || !path[6]))
    {
        d[0] = path[5];
        how = Dpathconf(d, DP_TRUNC_);
    }
    else if (path[0] && path[1] == ':')
    {
        d[0] = path[0];
        how = Dpathconf(d, DP_TRUNC_);
    }
    else
    {
        how = Dpathconf(".", DP_TRUNC_);
    }
    return how >= 0 && how != CUT_TO_8_3;       /* TOS without MiNT does not know the call, and cuts them, too */
#else
    return getenv("UAE_SHORT_NAMES") == NULL;   /* for tests */
#endif
}
