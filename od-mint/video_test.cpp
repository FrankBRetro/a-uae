/* UAE.TTP on another machine, for tests: no window. UAE_FRAMES=n: ends after so many pictures and writes the last one to UAE_PPM.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#include "sysconfig.h"
#include "sysdeps.h"
#if !defined(__MINT__) && !defined(UAE_NATIVE)
#include "video.h"
#include "view.h"
#include "input.h"
#include <string.h>
#include <stdlib.h>

static int shown, wanted, drawn;
static long lines;
static struct unix_video_frame last;

bool unix_video_setup(void) { return true; }
bool unix_video_init(int, int, int) { const char *s = getenv("UAE_FRAMES"); wanted = s ? atoi(s) : 0; return true; }
void unix_video_shutdown(void) { }

static struct view v;

/* UAE_MOUSE="picture x y button, picture x y button...": from that picture on the pointer is there */
static void mouse(void)
{
    static int x = -1, y, down;
    const char *s = getenv("UAE_MOUSE");
    while (s && *s)
    {
        int at, nx, ny, b;
        if (sscanf(s, "%d %d %d %d", &at, &nx, &ny, &b) == 4 && at == shown)
        {
            view_pointer(&v, nx, ny, x >= 0);
            x = nx;
            y = ny;
            if (b != down)
            {
                unix_input_mouse_button(0, b);
                down = b;
            }
        }
        s = strchr(s, ',');
        s += s != NULL;
    }
}

static void write_picture(void)
{
    FILE *o = getenv("UAE_PPM") && last.pixels ? fopen(getenv("UAE_PPM"), "wb") : NULL;
    if (!o)
    {
        return;
    }
    fprintf(o, "P6 %d %d 255\n", v.w, v.h);
    for (int y = v.y; y < v.y + v.h; y++)
    {
        for (int x = v.x; x < v.x + v.w; x++)
        {
            uae_u32 c = ((const uae_u32 *)(last.pixels + y * last.rowbytes))[x];
            fputc(c >> 16 & 255, o);
            fputc(c >> 8 & 255, o);
            fputc(c & 255, o);
        }
    }
    fclose(o);
    fprintf(stderr, "picture %d: %d x %d, %d bytes a line, %d a dot; %d were drawn, %ld lines\n", shown, last.width, last.height, last.rowbytes, last.pixbytes, drawn, lines);
}

int unix_video_poll(bool *quit_requested)       /* once for each picture of the Amiga, also if nothing has changed */
{
    mouse();
    if (++shown == wanted)
    {
        write_picture();
    }
    if (quit_requested)
    {
        *quit_requested = wanted && shown >= wanted;
    }
    return 0;
}

int unix_video_poll_window_events(bool *q) { return unix_video_poll(q); }
bool unix_video_get_frame_area(int *w, int *h) { *w = last.width; *h = last.height; return last.pixels != NULL; }

void unix_video_present(const struct unix_video_frame *f)
{
    last = *f;
    drawn++;
    lines += (unix_changed_last < f->height ? unix_changed_last : f->height - 1) - unix_changed_first + 1;
    if (view_update(&v, f->width, f->height))
    {
        fprintf(stderr, "view at picture %d: %d x %d at %d, %d\n", shown, v.w, v.h, v.x, v.y);
    }
}

void unix_video_set_title(const TCHAR *) { }
bool unix_video_set_window_mode(enum unix_video_window_mode, int, int, int, int) { return false; }
enum unix_video_window_mode unix_video_get_window_mode(void) { return UNIX_VIDEO_WINDOWED; }
float unix_video_get_display_refresh_rate(int) { return 0.0f; }
int unix_video_get_display_modes(int, struct unix_video_display_mode *, int) { return 0; }
void unix_video_set_mouse_grab(bool) { }
bool unix_video_get_mouse_grab(void) { return false; }
void unix_video_toggle_mouse_grab(void) { }
void unix_video_get_desktop(int *dw, int *dh, int *x, int *y, int *w, int *h) { if (dw) *dw = 640; if (dh) *dh = 480; if (x) *x = 0; if (y) *y = 0; if (w) *w = 640; if (h) *h = 480; }
int target_get_display(const TCHAR *) { return -1; }
const TCHAR *target_get_display_name(int, bool) { return NULL; }
#endif
