/* UAE.TTP: WinUAE's frames have the whole overscan area, most of it empty. The window is only as big as what the Amiga really displays:
 * it grows as soon as that is clear, and shrinks only after some seconds, so that it does not jump while a game loads.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#include "sysconfig.h"
#include "sysdeps.h"
#include "options.h"
#include "xwin.h"
#include "custom.h"
#include "drawing.h"
#include "inputdevice.h"
#include "picasso96.h"
#include "input.h"
#include "view.h"

enum { GROW = 8, SHRINK = 150, LEAST_WIDTH = 320, LEAST_HEIGHT = 200 };         /* frames; dots */

bool view_update(struct view *v, int frame_width, int frame_height)
{
    static struct view last, now;
    static int same;
    int real, hres, vres, w, h, x, y;
    struct view n;
    static bool card;
    if (adisplays[0].picasso_on)                /* a graphics card's picture has no borders */
    {
        bool other = !card || now.w != frame_width || now.h != frame_height;
        card = true;
        now.x = now.y = 0;
        now.w = frame_width;
        now.h = frame_height;
        *v = now;
        return other;
    }
    if (card)
    {
        card = false;
        now.w = 0;
    }
    if (!now.w)
    {
        now.w = VIEW_WIDTH < frame_width ? VIEW_WIDTH : frame_width;
        now.h = VIEW_HEIGHT < frame_height ? VIEW_HEIGHT : frame_height;
        now.x = (frame_width - now.w) / 2;
        now.y = (frame_height - now.h) / 2;
        *v = now;
        return true;
    }
    if (!get_custom_limits(&w, &h, &x, &y, &real, &hres, &vres, 0) || w <= 0 || h <= 0)
    {
        *v = now;
        return false;
    }
    n.w = w < LEAST_WIDTH ? LEAST_WIDTH : w;
    n.h = h < LEAST_HEIGHT ? LEAST_HEIGHT : h;
    n.w = n.w > frame_width ? frame_width : n.w;
    n.h = n.h > frame_height ? frame_height : n.h;
    n.x = x - (n.w - w) / 2;
    n.y = y - (n.h - h) / 2;
    n.x = n.x < 0 ? 0 : n.x > frame_width - n.w ? frame_width - n.w : n.x;
    n.y = n.y < 0 ? 0 : n.y > frame_height - n.h ? frame_height - n.h : n.y;
    if (n.x == last.x && n.y == last.y && n.w == last.w && n.h == last.h)
    {
        same++;
    }
    else
    {
        last = n;
        same = 0;
    }
    if ((n.x != now.x || n.y != now.y || n.w != now.w || n.h != now.h) && same >= (n.w < now.w || n.h < now.h ? SHRINK : GROW))
    {
        now = n;
        *v = now;
        return true;
    }
    *v = now;
    return false;
}

extern int mousehack_alive(void);

void view_pointer(const struct view *v, int x, int y, bool known)
{
    static int last_x, last_y;
    if (mousehack_alive())
    {
        setmousestate(0, 0, v->x + x, 1);
        setmousestate(0, 1, v->y + y, 1);
    }
    else if (known)
    {
        unix_input_mouse_motion(x - last_x, y - last_y);
    }
    last_x = x;
    last_y = y;
}
