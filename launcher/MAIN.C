/* Amiga: a list of Amigas to start. Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#include "FORMS.H"
#include "CONFIG.H"
#include <drag.h>
#include <easy.h>
#include <folder.h>
#include <share.h>
#include <table.h>
#include <tos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 60 };
static char file[MOST][16];
static int files, editing;                      /* the number of the one in the settings */

static int chosen(void)                         /* its number, or -1 */
{
    int r = table_picked(&main_list, -1);
    return r < 0 ? -1 : (int)table_tag(&main_list, r);
}

static char *path_of(int n, char *p)
{
    sprintf(p, "%s%s", home, file[n]);
    return p;
}

static void tell_about(void)
{
    char p[160], v[160], *t;
    int n = chosen();
    if (n < 0 || !(t = file_read(path_of(n, p), NULL)))
    {
        ctl_set_text(&main_what, "");
        return;
    }
    sprintf(v, "%.80s", *t == ';' ? t + 1 + (t[1] == ' ') : "");
    v[strcspn(v, "\r\n")] = 0;
    ctl_set_text(&main_what, strncmp(v, "amiga ", 6) ? v : "");
    free(t);
}

static void fill(const char *pick)
{
    FILEINFO *f;
    char p[160], row[220], name[60], disk[60], v[20], *t;
    int n, i, r;
    table_clear(&main_list);
    files = 0;
    sprintf(p, "%s*.UAE", home);
    n = folder_read(p, &f);
    for (i = 0; i < n && files < MOST; i++)
    {
        if (f[i].folder || strlen(f[i].name) > 14)
        {
            continue;
        }
        strcpy(file[files], f[i].name);
        t = file_read(path_of(files, p), NULL);
        if (!t)
        {
            continue;
        }
        get(t, "; amiga name", name, sizeof name);
        get(t, "; amiga disk0", disk, sizeof disk);
        get(t, "; amiga kick", v, sizeof v);
        sprintf(row, "%s\t%s\t%s", *name ? name : f[i].name, kick_name(atoi(v)), file_name(disk));
        r = table_add(&main_list, row, BLACK, files);
        if (pick ? !stricmp(pick, f[i].name) : r == 0)
        {
            table_pick(&main_list, r, 1);
        }
        files++;
        free(t);
    }
    if (n >= 0)
    {
        free(f);
    }
    ctl_redraw(&main_list);
    tell_about();
}

static void go(const char *config, const char *disk)
{
    const char *why = amiga_start(config, disk);
    if (why)
    {
        app_say(why);
    }
}

void m_start(FORM *f, CONTROL *c)
{
    char p[160];
    int n = chosen();
    if (n >= 0)
    {
        go(path_of(n, p), NULL);
    }
}

static void start_disk(const char *disk)        /* with the picked one if that is for games, or else with GAMES.UAE */
{
    char p[160];
    sprintf(p, "%sGAMES.UAE", home);
    go(p, disk);
}

void m_disk(FORM *f, CONTROL *c)
{
    char p[130];
    sprintf(p, "%s", setting_text("disks", ""));
    if (!*p)
    {
        sprintf(p, "%sDISKS\\", home);
    }
    if (file_pick(p, "Start a disk", "*.ADF"))
    {
        char folder[130];
        sprintf(folder, "%.*s", (int)(file_name(p) - p), p);
        set_setting_text("disks", folder);
        start_disk(p);
    }
}

/* ---- settings ---- */

static const char *const exacts[3][2] = { { "false", "false" }, { "true", "false" }, { "true", "true" } };
static const char *const fasts[5] = { "0", "1", "2", "4", "8" };

static void settings(int n)
{
    char p[160], v[160], w[20], *t = file_read(path_of(n, p), NULL);
    int i;
    if (!t)
    {
        return;
    }
    editing = n;
    ctl_set_text(&edit_name, get(t, "; amiga name", v, 41));
    i = atoi(get(t, "; amiga kick", v, sizeof v));
    ctl_set(&edit_kick, i >= 38 ? i - 35 : i >= 37 ? 2 : i >= 34 ? 1 : 0);
    ctl_set_text(&edit_disk0, get(t, "; amiga disk0", v, 121));
    ctl_set_text(&edit_disk1, get(t, "; amiga disk1", v, 121));
    ctl_set_text(&edit_folder, get(t, "; amiga drive", v, 121));
    ctl_set(&edit_joy, !strcmp(get(t, "joyport1", v, sizeof v), "kbd1"));
    get(t, "cycle_exact", v, sizeof v);
    get(t, "cpu_compatible", w, sizeof w);
    ctl_set(&edit_exact, !strcmp(v, "true") ? 2 : !strcmp(w, "true"));
    get(t, "fastmem_size", v, sizeof v);
    for (i = 4; i > 0 && strcmp(fasts[i], v); i--)
    {
    }
    ctl_set(&edit_fast, i);
    ctl_set(&edit_sound, strcmp(get(t, "sound_output", v, sizeof v), "none") != 0);
    ctl_set(&edit_quick, atoi(get(t, "floppy_speed", v, sizeof v)) > 100);
    free(t);
    form_show(&frm_edit);
}

void m_edit(FORM *f, CONTROL *c)
{
    int n = chosen();
    if (n >= 0)
    {
        settings(n);
    }
}

static const char *or_none(CONTROL *c)
{
    const char *s = ctl_text(c);
    return *s ? s : NULL;
}

void on_edit_ok(FORM *f, CONTROL *c)
{
    static const char *const keys[] = { "; amiga name", "; amiga disk0", "; amiga disk1", "; amiga drive" };
    CONTROL *const from[] = { &edit_name, &edit_disk0, &edit_disk1, &edit_folder };
    char p[160], b[20], *t = file_read(path_of(editing, p), NULL);
    int i;
    for (i = 0; i < 4 && t; i++)
    {
        t = put(t, keys[i], or_none(from[i]));
    }
    sprintf(b, "%d", kick_version(ctl_line(&edit_kick, p, sizeof p)));
    t = t ? put(t, "; amiga kick", b) : NULL;
    t = t ? put(t, "joyport1", ctl_value(&edit_joy) ? "kbd1" : "none") : NULL;
    t = t ? put(t, "cpu_compatible", exacts[ctl_value(&edit_exact)][0]) : NULL;
    t = t ? put(t, "cycle_exact", exacts[ctl_value(&edit_exact)][1]) : NULL;
    t = t ? put(t, "fastmem_size", fasts[ctl_value(&edit_fast)]) : NULL;
    t = t ? put(t, "sound_output", ctl_value(&edit_sound) ? "exact" : "none") : NULL;
    t = t ? put(t, "floppy_speed", ctl_value(&edit_quick) ? "800" : "100") : NULL;
    if (!t || !file_write(path_of(editing, p), t, strlen(t)))
    {
        app_say("The settings cannot be written.");
    }
    free(t);
    strcpy(b, file[editing]);
    fill(b);
}

static void pick_into(CONTROL *c, const char *title, const char *mask)
{
    char p[130];
    if (ctl_text(c)[0] && ctl_text(c)[1] == ':')
    {
        strcpy(p, ctl_text(c));
    }
    else
    {
        sprintf(p, "%sDISKS\\", home);
    }
    if (file_pick(p, title, mask))
    {
        ctl_set_text(c, p);
    }
}

void on_pick0(FORM *f, CONTROL *c)
{
    pick_into(&edit_disk0, "The first disk", "*.ADF");
}

void on_pick1(FORM *f, CONTROL *c)
{
    pick_into(&edit_disk1, "The second disk", "*.ADF");
}

void on_pick2(FORM *f, CONTROL *c)
{
    char p[130];
    sprintf(p, "%s", home);
    if (file_pick(p, "An .HDF file, or any file in the folder", "*.*"))
    {
        int k = strlen(p);
        if (k < 4 || stricmp(p + k - 4, ".HDF"))
        {
            *(char *)file_name(p) = 0;          /* its folder */
        }
        ctl_set_text(&edit_folder, p);
    }
}

void m_new(FORM *f, CONTROL *c)                 /* a copy of the picked one */
{
    char p[160], name[16], *t;
    int n = chosen(), i;
    if (n < 0 || !(t = file_read(path_of(n, p), NULL)))
    {
        return;
    }
    for (i = 1; i < 100; i++)
    {
        sprintf(name, "AMIGA%d.UAE", i);
        sprintf(p, "%s%s", home, name);
        if (!file_exists(p))
        {
            break;
        }
    }
    t = put(t, "; amiga name", "New Amiga");
    if (!t || !file_write(p, t, strlen(t)))
    {
        app_say("It cannot be written.");
        free(t);
        return;
    }
    free(t);
    fill(name);
    m_edit(f, c);
}

void m_delete(FORM *f, CONTROL *c)
{
    char p[160], q[200];
    int n = chosen();
    if (n >= 0)
    {
        sprintf(q, "Delete %s? Only the settings go, no disk.", file[n]);
        if (app_yes(q))
        {
            Fdelete(path_of(n, p));
            fill(NULL);
        }
    }
}

/* ---- the window ---- */

void on_bar(FORM *f, CONTROL *c)
{
    static const HANDLER does[] = { m_start, m_disk, NULL, m_new, m_edit };
    int n = (int)ctl_value(c);
    if (does[n])
    {
        does[n](f, c);
    }
}

void on_list(FORM *f, CONTROL *c)
{
    if (f->clicks == 2)
    {
        m_start(f, c);
    }
}

void on_pick(FORM *f, CONTROL *c)
{
    tell_about();
}

void on_open(FORM *f, CONTROL *c)
{
    char b[60], t[90];
    kick_count(b);
    sprintf(t, *b ? "Kickstarts in KICK: %s" : "There is no Kickstart in the folder KICK yet.", b);
    ctl_set_text(&main_roms, t);
    fill(NULL);
}

void on_done(FORM *f, CONTROL *c)
{
    app_quit();
}

void m_quit(FORM *f, CONTROL *c)
{
    app_quit();
}

static int given;

/* from the command line, a double click in the desktop or dropped on the window */
static void from_outside(const char *path)
{
    int k = strlen(path);
    given = 1;
    if (k > 4 && !stricmp(path + k - 4, ".ADF"))
    {
        start_disk(path);
    }
    else
    {
        go(path, NULL);
    }
}

void on_drop(FORM *f, CONTROL *c)
{
    char b[130];
    const char *s = drop_text();
    int n = strcspn(s, "\r\n");
    if (n && n < 130)
    {
        sprintf(b, "%.*s", n, s);
        from_outside(b);
    }
}

void start(void)
{
    int n;
    home[0] = (char)('A' + Dgetdrv());
    home[1] = ':';
    Dgetpath(home + 2, 0);
    n = strlen(home);
    if (home[n - 1] != '\\')
    {
        strcpy(home + n, "\\");
    }
    ctl_set_text(&about_version, "Version " APP_VERSION);
    share_files(from_outside);
    if (given)                                  /* started for a file: that is all there is to do */
    {
        app_quit();
        return;
    }
    form_show(&frm_main);
}
