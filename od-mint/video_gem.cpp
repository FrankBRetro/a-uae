/* UAE.TTP: the Amiga's picture in a GEM window, and keyboard, mouse and joystick from there.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later
 *
 * GEM tells which key was pressed, never that it was let go. So there is a small routine in the keyboard's vector; what it notes is
 * only used while our window is in front. SpriNT gives the joystick (GEMDOS 0x1f7). */
#include "sysconfig.h"
#include "sysdeps.h"
#include "options.h"
#include "inputdevice.h"
#include "video.h"
#include "input.h"
#if defined(__MINT__) || defined(UAE_NATIVE)       /* UAE_NATIVE: a 64-bit program for SpriNTtoMac */
#include <gem.h>
#include <mint/osbind.h>
#include <mint/mintbind.h>
#include <mint/cookie.h>
#ifdef __MINT__
#include <mint/sysvars.h>
#endif
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include "view.h"

static short our_vdi, window = -1, planes, app = -1, desk_x, desk_y, desk_w, desk_h;
static short in_x, in_y, in_w, in_h;            /* the inside of the window */
static bool quit, front, sprint;
static struct view view;                        /* what part of it */
static int pan_x, pan_y;                        /* and how much of that is left of and above the window, if it is bigger than the screen */
static struct unix_video_frame last;            /* what is shown: its memory stays where it is */
static uae_u8 *room;                            /* one picture in the screen's own form */
static size_t room_size;
static uae_u8 *planar;
static uae_u8 nearest[4096];
static short mouse_x, mouse_y, buttons;
static bool mouse_known, pointer_hidden;

/* ---- keyboard ---- */

#ifdef UAE_NATIVE                               /* SpriNTtoMac tells these programs when a key is let go */
static int next_key(void)
{
    return nv_key();
}

static void unhook(void)
{
}
#else
extern "C"
{
extern volatile uae_u8 uae_keys[256];
extern volatile short uae_key_in;
extern long uae_key_old;
void uae_key_hook(void);
}
__asm__(
    "   .data\n   .even\n"
    "   .globl _uae_keys, _uae_key_in, _uae_key_old, _uae_key_hook\n"
    "_uae_key_in: .word 0\n"
    "_uae_keys: .skip 256\n"
    "   .text\n   .even\n"
    "   .ascii \"XBRAWUAE\"\n"
    "_uae_key_old: .long 0\n"
    "_uae_key_hook:\n"
    "   movem.l %d1/%a0,-(%sp)\n"
    "   move.w  _uae_key_in,%d1\n"
    "   lea     _uae_keys,%a0\n"
    "   move.b  %d0,(%a0,%d1.w)\n"
    "   addq.w  #1,%d1\n"
    "   and.w   #255,%d1\n"
    "   move.w  %d1,_uae_key_in\n"
    "   movem.l (%sp)+,%d1/%a0\n"
    "   move.l  _uae_key_old,-(%sp)\n"
    "   rts\n");

static short key_out;
static bool hooked;

static long *key_vector(void)                   /* the one before Kbdvbase()'s table, since TOS 2 */
{
    return (long *)Kbdvbase() - 1;
}

static long hook_in(void)
{
    long *v = key_vector();
    short sr;
    __asm__ volatile ("move.w %%sr,%0; or.w #0x700,%%sr" : "=d"(sr));
    uae_key_old = *v;
    *v = (long)uae_key_hook;
    __asm__ volatile ("move.w %0,%%sr" : : "d"(sr));
    return 0;
}

static long hook_out(void)
{
    long *v = key_vector();
    if (*v == (long)uae_key_hook)
    {
        *v = uae_key_old;
    }
    return 0;
}

static void unhook(void)
{
    if (hooked)
    {
        hooked = false;
        Supexec(hook_out);
    }
}

static int next_key(void)
{
    int c;
    if (key_out == uae_key_in)
    {
        return -1;
    }
    c = uae_keys[key_out];
    key_out = (key_out + 1) & 255;
    return c;
}
#endif

static void at_signal(int)
{
    unhook();
    quit = true;
}

/* the Atari's scan codes 0 to 0x72 as those of USB, which od-unix/input.cpp has */
static const uae_u8 usb[0x73] =
{
    0, 41, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 45, 46, 42, 43, 20, 26, 8, 21, 23, 28, 24, 12, 18, 19, 47, 48, 40, 224, 4, 22,
    7, 9, 10, 11, 13, 14, 15, 51, 52, 53, 225, 49, 29, 27, 6, 25, 5, 17, 16, 54, 55, 56, 229, 0, 226, 44, 57, 58, 59, 60, 61, 62,
    63, 64, 65, 66, 67, 0, 0, 74, 82, 0, 86, 80, 0, 79, 87, 0, 81, 0, 73, 76, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    100, 69, 68, 47, 48, 84, 85, 95, 96, 97, 92, 93, 94, 89, 90, 91, 98, 99, 88
};
enum { KP_0 = 98, KP_2 = 90, KP_4 = 92, KP_6 = 94, KP_8 = 96, ALTERNATE = 0x38, COMMAND_LEFT = 227 };

/* the joystick in port 1 is the first keyboard layout, that of the number block: then the arrow keys and Alternate are it too */
static bool arrows_steer(void)
{
    return currprefs.jports[1].jd[0].id == JSEM_KBDLAYOUT;
}

static void key(int code, bool down)
{
    int k = code < 0x73 ? usb[code] : 0;
    if (arrows_steer())
    {
        k = code == 0x48 ? KP_8 : code == 0x50 ? KP_2 : code == 0x4b ? KP_4 : code == 0x4d ? KP_6 : code == ALTERNATE ? KP_0 : k;
    }
    if (k)
    {
        unix_input_keyboard_key(k, down, 0);
    }
}

static int keys(void)
{
    int n = 0, c;
    while ((c = next_key()) >= 0)
    {
        if (c >= 0xf6)                          /* a report of the mouse or the clock, not a key */
        {
            continue;
        }
        if (front)
        {
            key(c & 127, !(c & 128));
            n++;
        }
    }
    return n;
}

static int stick(void)
{
#ifdef UAE_NATIVE
    return nv_stick();
#else
    return (int)(trap_1_w(0x1f7) & 255);
#endif
}

static void joystick(void)
{
    static int was;
    static const uae_u8 code[8] = { KP_8, KP_2, KP_4, KP_6, 0, 0, 0, KP_0 };
    int now = sprint && front ? stick() : 0, i;
    if (now > 255 || now < 0)
    {
        now = 0;
    }
    for (i = 0; i < 8 && now != was; i++)
    {
        if (((now ^ was) >> i & 1) && code[i])
        {
            unix_input_keyboard_key(code[i], now >> i & 1, 0);
        }
    }
    was = now;
}

/* ---- the picture ---- */

static void colours(void)                       /* for screens with a palette */
{
    static const uae_u8 hard[16] = { 0, 255, 1, 2, 4, 6, 3, 5, 7, 8, 9, 10, 12, 14, 11, 13 }, hard4[4] = { 0, 3, 1, 2 };
    short pen[256][3];
    int n = 1 << planes, i, k;
    for (i = 0; i < n; i++)
    {
        vq_color(our_vdi, i, 1, pen[i]);
    }
    if (n == 2)
    {
        pen[0][0] = pen[0][1] = pen[0][2] = 1000;
        pen[1][0] = pen[1][1] = pen[1][2] = 0;
    }
    for (i = 0; i < 4096; i++)
    {
        long r = (i >> 8) * 1000L / 15, g = (i >> 4 & 15) * 1000L / 15, b = (i & 15) * 1000L / 15, least = 0x7fffffffL;
        int best = 0;
        for (k = 0; k < n && k < 255; k++)
        {
            long x = r - pen[k][0], y = g - pen[k][1], z = b - pen[k][2], d = 3 * x * x + 6 * y * y + z * z;
            if (d < least)
            {
                least = d;
                best = k;
            }
        }
        nearest[i] = planes == 8 ? (best < 16 ? hard[best] : best) : planes == 4 ? hard[best] & 15 : planes == 2 ? hard4[best] : best;
    }
}

/* memory that the VDI can see */
#ifdef UAE_NATIVE
#define get(n) Malloc((long)(n))
static void give(void *p)
{
    if (p)
    {
        Mfree(p);
    }
}
#define DOT(c) nv_rgb((c) >> 16 & 255, (c) >> 8 & 255, (c) & 255)
#define WORD(c) (uae_u16)(((c) >> 8 & 255) | (c) << 8)
#else
#define get(n) malloc(n)
#define give(p) free(p)
#define DOT(c) (c)
#define WORD(c) (c)
#endif

static bool enough(size_t n)
{
    if (n > room_size)
    {
        give(room);
        give(planar);
        room = (uae_u8 *)get(n);
        planar = planes <= 8 ? (uae_u8 *)get(n) : NULL;
        room_size = room && (planes > 8 || planar) ? n : 0;
    }
    return room_size >= n;
}

/* the frame as the VDI wants it; 32 bits are already right if the lines are as long as the VDI thinks */
static bool as_screen(MFDB *m)
{
    int w = last.width, h = last.height, words = (w + 15) / 16, x, y, p;
    memset(m, 0, sizeof *m);
    m->fd_w = words * 16;
    m->fd_h = h;
    m->fd_wdwidth = words;
    m->fd_nplanes = planes;
#ifndef UAE_NATIVE                              /* there it is another order of the bytes */
    if (planes == 32 && last.pixbytes == 4 && last.rowbytes % 64 == 0)
    {
        m->fd_w = last.rowbytes / 4;
        m->fd_wdwidth = last.rowbytes / 64;
        m->fd_addr = (void *)last.pixels;
        return true;
    }
#endif
    if (last.pixbytes != 4 || !enough((size_t)words * 2 * planes * h))
    {
        return false;
    }
    if (planes <= 8)
    {
        memset(room, 0, (size_t)words * 2 * planes * h);
    }
    for (y = 0; y < h; y++)
    {
        const uae_u32 *s = (const uae_u32 *)(last.pixels + y * last.rowbytes);
        if (planes == 32)
        {
            uae_u32 *d = (uae_u32 *)(room + (size_t)y * words * 64);
            for (x = 0; x < w; x++)
            {
                uae_u32 c = *s++;
                *d++ = DOT(c);
            }
        }
        else if (planes == 16)
        {
            uae_u16 *d = (uae_u16 *)(room + (size_t)y * words * 32);
            for (x = 0; x < w; x++)
            {
                uae_u32 c = *s++;
                uae_u16 v = (c >> 8 & 0xf800) | (c >> 5 & 0x7e0) | (c >> 3 & 31);
                *d++ = WORD(v);
            }
        }
        else
        {
            uae_u16 *d = (uae_u16 *)(room + (size_t)y * words * 2);
            size_t plane = (size_t)words * h;
            for (x = 0; x < w; x++)
            {
                uae_u32 c = *s++;
                int n = nearest[(c >> 12 & 0xf00) | (c >> 8 & 0xf0) | (c >> 4 & 15)];
                for (p = 0; n; p++, n >>= 1)
                {
                    if (n & 1)
                    {
                        d[(x >> 4) + p * plane] |= WORD((uae_u16)(0x8000 >> (x & 15)));
                    }
                }
            }
        }
    }
    m->fd_addr = room;
    if (planes <= 8)
    {
        MFDB to = *m;
        m->fd_stand = 1;
        to.fd_addr = planar;
        vr_trnfm(our_vdi, m, &to);
        *m = to;
    }
    return true;
}

/* where the view begins on the screen */
static int view_left(void)
{
    return view.w > in_w ? in_x - pan_x : in_x + (in_w - view.w) / 2;
}

static int view_top(void)
{
    return view.h > in_h ? in_y - pan_y : in_y + (in_h - view.h) / 2;
}

static void draw(short ax, short ay, short aw, short ah, bool all)              /* what is visible of this part. all: the borders too */
{
    MFDB from, screen;
    short x, y, w, h;
    int left, top;
    bool there;
    if (window < 0 || aw <= 0 || ah <= 0)
    {
        return;
    }
    there = last.pixels && as_screen(&from);
    memset(&screen, 0, sizeof screen);
    left = view_left();
    top = view_top();
    wind_update(BEG_UPDATE);
    v_hide_c(our_vdi);
    wind_get(window, WF_FIRSTXYWH, &x, &y, &w, &h);
    while (w > 0 && h > 0)
    {
        short x1 = x > ax ? x : ax, y1 = y > ay ? y : ay, x2 = x + w < ax + aw ? x + w : ax + aw, y2 = y + h < ay + ah ? y + h : ay + ah;
        if (x1 < desk_x) x1 = desk_x;
        if (y1 < desk_y) y1 = desk_y;
        if (x2 > desk_x + desk_w) x2 = desk_x + desk_w;
        if (y2 > desk_y + desk_h) y2 = desk_y + desk_h;
        if (x1 < x2 && y1 < y2)
        {
            short p[8];
            if (all || !there)
            {
                short b[4];
                b[0] = x1;
                b[1] = y1;
                b[2] = x2 - 1;
                b[3] = y2 - 1;
                vsf_color(our_vdi, 1);
                vr_recfl(our_vdi, b);
            }
            p[4] = x1 > left ? x1 : left;
            p[5] = y1 > top ? y1 : top;
            p[6] = (x2 < left + view.w ? x2 : left + view.w) - 1;
            p[7] = (y2 < top + view.h ? y2 : top + view.h) - 1;
            if (there && p[4] <= p[6] && p[5] <= p[7])
            {
                p[0] = p[4] - left + view.x;
                p[1] = p[5] - top + view.y;
                p[2] = p[6] - left + view.x;
                p[3] = p[7] - top + view.y;
                vro_cpyfm(our_vdi, S_ONLY, p, &from, &screen);
            }
        }
        wind_get(window, WF_NEXTXYWH, &x, &y, &w, &h);
    }
    v_show_c(our_vdi, 1);
    wind_update(END_UPDATE);
}

/* ---- what od-unix/graphics.cpp calls ---- */

bool unix_video_setup(void)
{
    return true;
}

static void inside(void)
{
    wind_get(window, WF_WORKXYWH, &in_x, &in_y, &in_w, &in_h);
}

bool unix_video_init(int width, int height, int)
{
    short work_in[11], work_out[57], d, x, y, w, h, i;
    long value;
    if (window >= 0)
    {
        return true;
    }
    width = width > VIEW_WIDTH ? VIEW_WIDTH : width;            /* the borders are not shown: view.cpp */
    height = height > VIEW_HEIGHT ? VIEW_HEIGHT : height;
    app = appl_init();
    if (app < 0)
    {
        return false;
    }
    shel_write(9, 1, 1, NULL, NULL);            /* AP_TERM is understood */
    sprint = Getcookie(0x53707254L, &value) == C_FOUND;         /* SprT */
    our_vdi = graf_handle(&d, &d, &d, &d);
    for (i = 0; i < 10; i++)
    {
        work_in[i] = 1;
    }
    work_in[10] = 2;
    v_opnvwk(work_in, &our_vdi, work_out);
    if (!our_vdi)
    {
        appl_exit();
        return false;
    }
    vq_extnd(our_vdi, 1, work_out);
    planes = work_out[4];
    if (planes <= 8)
    {
        colours();
    }
    vsf_interior(our_vdi, FIS_SOLID);
    wind_get(0, WF_WORKXYWH, &desk_x, &desk_y, &desk_w, &desk_h);
    wind_calc(WC_BORDER, NAME | CLOSER | MOVER, desk_x, desk_y, width, height, &x, &y, &w, &h);
    if (w > desk_w)
    {
        w = desk_w;
    }
    if (h > desk_h)
    {
        h = desk_h;
    }
    window = wind_create(NAME | CLOSER | MOVER, desk_x, desk_y, desk_w, desk_h);
    if (window < 0)
    {
        v_clsvwk(our_vdi);
        appl_exit();
        return false;
    }
    wind_set_str(window, WF_NAME, "Amiga");
    wind_open(window, desk_x + (desk_w - w) / 2, desk_y + (desk_h - h) / 2, w, h);
    inside();
    graf_mouse(ARROW, NULL);
    signal(SIGTERM, at_signal);
    signal(SIGQUIT, at_signal);
    signal(SIGINT, at_signal);
    atexit(unhook);
#ifndef UAE_NATIVE
    if (Sversion() >= 0 && !hooked)
    {
        Supexec(hook_in);
        hooked = true;
    }
#endif
    return true;
}

void unix_video_shutdown(void)
{
    unhook();
    if (window >= 0)
    {
        if (pointer_hidden)
        {
            graf_mouse(M_ON, NULL);
            pointer_hidden = false;
        }
        wind_close(window);
        wind_delete(window);
        window = -1;
        v_clsvwk(our_vdi);
        appl_exit();
    }
}

static void pointer(bool hide)
{
    if (hide != pointer_hidden)
    {
        graf_mouse(hide ? M_OFF : M_ON, NULL);
        pointer_hidden = hide;
    }
}

/* If the picture is bigger than the window, it moves with the pointer: at the window's edge one sees the picture's */
static void pan(int x, int y)
{
    int px = view.w > in_w && in_w > 1 ? (long)x * (view.w - in_w) / (in_w - 1) : 0;
    int py = view.h > in_h && in_h > 1 ? (long)y * (view.h - in_h) / (in_h - 1) : 0;
    if (px != pan_x || py != pan_y)
    {
        pan_x = px;
        pan_y = py;
        draw(in_x, in_y, in_w, in_h, false);
    }
}

static void mouse(void)
{
    short x, y, b, k;
    bool here;
    graf_mkstate(&x, &y, &b, &k);
    here = front && x >= in_x && y >= in_y && x < in_x + in_w && y < in_y + in_h;
    pointer(here);
    if (here && (!mouse_known || x != mouse_x || y != mouse_y))
    {
        pan(x - in_x, y - in_y);
        view_pointer(&view, x - view_left(), y - view_top(), mouse_known);
    }
    if (here || buttons)
    {
        short now = here ? b : 0;
        if ((now ^ buttons) & 1)
        {
            unix_input_mouse_button(0, now & 1);
        }
        if ((now ^ buttons) & 2)
        {
            unix_input_mouse_button(1, now & 2);
        }
        buttons = now;
    }
    mouse_x = x;
    mouse_y = y;
    mouse_known = here;
}

void sound_look(void);                          /* sound_falcon.cpp */

int unix_video_poll(bool *quit_requested)
{
    short msg[8], d, top, n;
    int got = 0;
    sound_look();
    if (window < 0)
    {
        return 0;
    }
    for (n = 0; n < 12; n++)
    {
        short ev = evnt_multi(MU_MESAG | MU_KEYBD | MU_TIMER, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, msg, 0, &d, &d, &d, &d, &d, &d);
        if (ev & MU_MESAG)
        {
            got = 1;
            switch (msg[0])
            {
            case WM_REDRAW:
                draw(msg[4], msg[5], msg[6], msg[7], true);
                break;
            case WM_TOPPED:
                wind_set(window, WF_TOP, 0, 0, 0, 0);
                break;
            case WM_MOVED:
                wind_set(window, WF_CURRXYWH, msg[4], msg[5], msg[6], msg[7]);
                inside();
                break;
            case WM_CLOSED:
            case AP_TERM:
                quit = true;
            }
        }
        else if (!(ev & MU_KEYBD))              /* keys come through the hook; those of GEM only have to be taken away */
        {
            break;
        }
    }
    wind_get(0, WF_TOP, &top, &d, &d, &d);
    if (front && top != window)
    {
        front = false;
        unix_input_release_keys();
    }
    front = top == window;
    got |= keys() > 0;
    joystick();
    mouse();
    if (quit && quit_requested)
    {
        *quit_requested = true;
    }
    return got;
}

int unix_video_poll_window_events(bool *quit_requested)
{
    return unix_video_poll(quit_requested);
}

bool unix_video_get_frame_area(int *width, int *height)
{
    *width = last.width;
    *height = last.height;
    return last.pixels != NULL;
}

/* the window gets the size of the view, and stays on the screen */
static void fit(void)
{
    short x, y, w, h;
    wind_calc(WC_BORDER, NAME | CLOSER | MOVER, in_x, in_y, view.w, view.h, &x, &y, &w, &h);
    w = w > desk_w ? desk_w : w;
    h = h > desk_h ? desk_h : h;
    x = x + w > desk_x + desk_w ? desk_x + desk_w - w : x;
    y = y + h > desk_y + desk_h ? desk_y + desk_h - h : y;
    x = x < desk_x ? desk_x : x;
    y = y < desk_y ? desk_y : y;
    wind_set(window, WF_CURRXYWH, x, y, w, h);
    inside();
}

void unix_video_present(const struct unix_video_frame *frame)
{
    bool other = frame->width != last.width || frame->height != last.height;
    last = *frame;
    if (view_update(&view, last.width, last.height))
    {
        other = true;
        if (window >= 0 && (view.w != in_w || view.h != in_h))
        {
            fit();
        }
    }
    if (other || unix_changed_last >= last.height)
    {
        draw(in_x, in_y, in_w, in_h, other);
    }
    else                                        /* a graphics card: only the lines that have changed */
    {
        draw(in_x, view_top() + unix_changed_first - view.y, in_w, unix_changed_last - unix_changed_first + 1, false);
    }
}

void unix_video_set_title(const TCHAR *title)
{
    static char name[80];
    if (window >= 0)
    {
        strncpy(name, title, 79);
        wind_set_str(window, WF_NAME, name);
    }
}

bool unix_video_set_window_mode(enum unix_video_window_mode mode, int, int, int, int)
{
    return mode == UNIX_VIDEO_WINDOWED;
}

enum unix_video_window_mode unix_video_get_window_mode(void)
{
    return UNIX_VIDEO_WINDOWED;
}

float unix_video_get_display_refresh_rate(int)
{
    return 0.0f;
}

int unix_video_get_display_modes(int, struct unix_video_display_mode *, int)
{
    return 0;
}

void unix_video_get_desktop(int *dw, int *dh, int *x, int *y, int *w, int *h)
{
    if (dw) *dw = desk_w ? desk_w : 640;
    if (dh) *dh = desk_h ? desk_h : 480;
    if (x) *x = desk_x;
    if (y) *y = desk_y;
    if (w) *w = desk_w ? desk_w : 640;
    if (h) *h = desk_h ? desk_h : 480;
}

void unix_video_set_mouse_grab(bool)
{
}

bool unix_video_get_mouse_grab(void)
{
    return front;
}

void unix_video_toggle_mouse_grab(void)
{
}

int target_get_display(const TCHAR *)
{
    return -1;
}

const TCHAR *target_get_display_name(int, bool)
{
    return NULL;
}
#endif
