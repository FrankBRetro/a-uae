/* Amiga: configurations, Kickstarts and starting. Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#include "CONFIG.H"
#include <easy.h>
#include <folder.h>
#include <gem.h>
#include <tos.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char home[130];

/* ---- key=value ---- */

static const char *line_of(const char *text, const char *key)
{
    int n = strlen(key);
    while (*text)
    {
        if (!strnicmp(text, key, n) && text[n] == '=')
        {
            return text;
        }
        text += strcspn(text, "\n");
        text += *text != 0;
    }
    return NULL;
}

char *get(const char *text, const char *key, char *value, int size)
{
    const char *p = line_of(text, key);
    int n = 0;
    if (p)
    {
        p += strlen(key) + 1;
        n = strcspn(p, "\r\n");
        n = n < size ? n : size - 1;
        memcpy(value, p, n);
    }
    value[n] = 0;
    return value;
}

char *put(char *text, const char *key, const char *value)
{
    const char *p = line_of(text, key);
    int at = p ? (int)(p - text) : (int)strlen(text), gone = 0, k;
    char *n, add[260];
    if (p)
    {
        gone = strcspn(p, "\n");
        gone += p[gone] != 0;
    }
    else if (at && text[at - 1] != '\n')
    {
        at = strlen(text);
    }
    add[0] = 0;
    if (value)
    {
        sprintf(add, "%s%.100s=%.140s\r\n", at && text[at - 1] != '\n' ? "\r\n" : "", key, value);
    }
    k = strlen(add);
    n = malloc(strlen(text) - gone + k + 1);
    if (n)
    {
        memcpy(n, text, at);
        memcpy(n + at, add, k);
        strcpy(n + at + k, text + at + gone);
    }
    free(text);
    return n;
}

/* ---- Kickstarts ---- */

static const struct { const char *name; int version; } kicks[] = { { "1.2", 33 }, { "1.3", 34 }, { "2.04", 37 }, { "2.05", 38 }, { "3.0", 39 }, { "3.1", 40 } };
enum { KICKS = sizeof kicks / sizeof *kicks };

const char *kick_name(int version)
{
    int i;
    for (i = 0; i < KICKS; i++)
    {
        if (kicks[i].version == version)
        {
            return kicks[i].name;
        }
    }
    return "?";
}

int kick_version(const char *name)
{
    int i;
    for (i = 0; i < KICKS; i++)
    {
        if (!strcmp(kicks[i].name, name))
        {
            return kicks[i].version;
        }
    }
    return 0;
}

/* what is in a file: 33 to 40, or 0. The sum of all longs, with the carries added again, is all ones in a good one */
static int kick_in(const char *path)
{
    long size;
    unsigned long *l = (unsigned long *)file_read(path, &size), sum = 0;
    int i, v = 0;
    if (l && (size == 262144 || size == 524288) && (l[0] == 0x11114ef9 || l[0] == 0x11144ef9))
    {
        for (i = 0; i < size / 4; i++)
        {
            unsigned long s = sum + l[i];
            sum = s < sum ? s + 1 : s;
        }
        v = (int)(l[3] >> 16);
        if (v == 37 && (l[3] & 0xffff) >= 299)  /* 2.05 counts on from 2.04 */
        {
            v = 38;
        }
        if (sum != 0xffffffffUL && !(size == 524288 && l[0] == 0x11114ef9))      /* one of 256 KB that stands there twice has another sum */
        {
            v = 0;
        }
    }
    free(l);
    return v;
}

static int kick_each(int version, char *path, char *names)
{
    FILEINFO *f;
    char p[160];
    int n, i, k, found = 0;
    unsigned long there = 0;
    sprintf(p, "%sKICK\\*.*", home);
    n = folder_read(p, &f);
    for (i = 0; i < n; i++)
    {
        int v;
        if (f[i].folder || f[i].size < 262144 || f[i].size > 524288)
        {
            continue;
        }
        sprintf(p, "%sKICK\\%.60s", home, f[i].name);
        v = kick_in(p);
        if (v >= 33 && v <= 40)
        {
            there |= 1UL << (v - 33);
        }
        if (version && v == version)
        {
            strcpy(path, p);
            found = 1;
            break;
        }
    }
    if (n >= 0)
    {
        free(f);
    }
    if (names)
    {
        *names = 0;
        for (k = 0; k < KICKS; k++)
        {
            if (there >> (kicks[k].version - 33) & 1)
            {
                sprintf(names + strlen(names), "%s%s", *names ? ", " : "", kicks[k].name);
                found++;
            }
        }
    }
    return found;
}

int kick_find(int version, char *path)
{
    return kick_each(version, path, NULL);
}

int kick_count(char *names)
{
    return kick_each(0, NULL, names);
}

/* ---- disks ---- */

int second_disk(const char *first, char *second)
{
    int i;
    strcpy(second, first);
    for (i = strlen(second) - 1; i >= 0 && second[i] != '\\'; i--)
    {
        int alone = !(i && isdigit((unsigned char)second[i - 1])) && !isdigit((unsigned char)second[i + 1]);
        if (alone && second[i] == '1')
        {
            second[i] = '2';
            if (file_exists(second))
            {
                return 1;
            }
            second[i] = '1';
        }
    }
    *second = 0;
    return 0;
}

/* a file's whole path: a name alone lies in the folder DISKS */
static void whole(const char *name, char *path)
{
    if (!*name)
    {
        *path = 0;
    }
    else if (name[1] == ':')
    {
        strcpy(path, name);
    }
    else
    {
        sprintf(path, "%s%s%.90s", home, strchr(name, '\\') ? "" : "DISKS\\", name);
    }
}

/* C:\X\Y as UAE.TTP wants it, a program with paths as in Unix: /dev/c/X/Y. /c/X/Y would be a folder C on the drive that is in use */
static void unix_path(const char *path, char *u)
{
    char *p;
    sprintf(u, "/dev/%c%s", tolower((unsigned char)path[0]), path + 2);
    for (p = u; *p; p++)
    {
        *p = *p == '\\' ? '/' : *p;
    }
}

/* ---- */

const char *amiga_start(const char *config, const char *disk)
{
    static char why[240];
    static int number;
    static const char *const drive[2] = { "; amiga disk0", "; amiga disk1" }, *const slot[2] = { "floppy0", "floppy1" };
    char *t = file_read(config, NULL), v[160], p[160], u[170], out[160];
    int i, k;
    if (!t)
    {
        return "This configuration cannot be read.";
    }
    get(t, "; amiga kick", v, sizeof v);
    k = atoi(v);
    if (k && !kick_find(k, p))
    {
        sprintf(why, "Kickstart %s is missing. Put its file into the folder KICK beside this program. Its name does not matter, but it must not be packed.", kick_name(k));
        free(t);
        return why;
    }
    if (k)
    {
        unix_path(p, u);
        t = put(t, "kickstart_rom_file", u);
    }
    for (i = 0; i < 2 && t; i++)
    {
        get(t, drive[i], v, sizeof v);
        whole(v, p);
        if (disk && i == 0)
        {
            strcpy(p, disk);
        }
        else if (disk)
        {
            second_disk(disk, p);
        }
        if (*p && !file_exists(p))
        {
            sprintf(why, "The disk is missing: %.120s", p);
            free(t);
            return why;
        }
        if (*p)
        {
            unix_path(p, u);
            t = put(t, slot[i], u);
        }
    }
    if (t)
    {
        get(t, "; amiga drive", v, sizeof v);
        if (*v)
        {
            if (v[1] != ':')
            {
                sprintf(p, "%s%.90s", home, v);
                strcpy(v, p);
            }
            k = strlen(v);
            if (k > 3 && v[k - 1] == '\\')
            {
                v[--k] = 0;
            }
            unix_path(v, u);
            if (k > 4 && !stricmp(v + k - 4, ".HDF"))
            {
                sprintf(p, "rw,DH0:%s,32,1,2,512,0,,uae0", u);
                t = put(t, "hardfile2", p);
            }
            else
            {
                sprintf(p, "rw,DH0:Harddisk:%s,0", u);
                t = put(t, "filesystem2", p);
            }
        }
    }
    sprintf(p, "%sUAE.TTP", home);
    if (t && !file_exists(p))
    {
        free(t);
        return "UAE.TTP has to be in the folder of this program.";
    }
    sprintf(out, "%sRUN%d.CFG", home, number++ % 4);            /* up to four at once: each reads its own */
    if (!t || !file_write(out, t, strlen(t)))
    {
        free(t);
        return t ? "The program's folder cannot be written to." : "There is not enough memory.";
    }
    free(t);
    unix_path(out, u);
    sprintf(v + 1, "-f %s", u);
    v[0] = (char)strlen(v + 1);
    /* a GEM program, whatever its name says, and in its own folder */
    Dsetdrv(home[0] - 'A');
    Dsetpath(home + 2);
    return shel_write(1, 1, 100, p, v) > 0 ? NULL : "UAE.TTP could not be started.";
}

/* The kernel's list of processes knows it from the first moment, the AES only when it has come so far */
int amigas_running(void)
{
    FILEINFO *f;
    int n = folder_read("U:\\PROC\\UAE.*", &f);
    if (n >= 0)
    {
        free(f);
    }
    return n > 0 ? n : appl_find("UAE     ") >= 0;
}
