/* UAE.TTP: which part of the Amiga's picture is shown. Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef UAE_OD_MINT_VIEW_H
#define UAE_OD_MINT_VIEW_H
enum { VIEW_WIDTH = 640, VIEW_HEIGHT = 512 };  /* until the Amiga shows something: 320 x 256, twice as big */
struct view { int x, y, w, h; };               /* a part of the frame */
bool view_update(struct view *v, int frame_width, int frame_height);            /* once for each frame. true: it is another one now */
#endif
