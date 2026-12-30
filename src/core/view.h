/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#ifndef VIEW_H
#define VIEW_H

#include <stddef.h>
#include <stdint.h>

#include "layout.h"

/* The narrowest and widest that a page may be drawn, in pixels. We draw whole
 * pages, so the widest is limited by memory. */
#define VIEW_ZOOM_MIN 100
#define VIEW_ZOOM_MAX 4000

/*
 * view: the part of a layout that the window shows.
 *   Positions on the paper are in units, as in layout.h, so that they survive a
 *   change of zoom. Anything on the screen is in pixels. Both grow to the right
 *   and downwards.
 */

struct view {
  int64_t x, y;          // top left of the window on the paper, in units
  int     zoom;          // width of a page, in pixels
  int     width, height; // of the window, in pixels
};

/*
 * A view has limits: the zoom is one we can draw, and the window does not go
 * past an end of the document. Every function here returns a view within them,
 * and needs to be given one, except for view_resize.
 */

/* Give the window a new size, in pixels. A view starts here, as this takes one
 * with only the zoom set. */
struct view view_resize(struct view v, const struct layout *l, int width,
                        int height);

/* Move the window over the paper by some pixels, stopping at the ends. */
struct view view_scroll(struct view v, const struct layout *l, int dx, int dy);

/* Move the window to the top of the first page, or the bottom of the last. */
struct view view_goto_top(struct view v, const struct layout *l);
struct view view_goto_bottom(struct view v, const struct layout *l);

/* Change the zoom, keeping the middle of the window where it is on the paper,
 * unless that would go past an end. */
struct view view_zoom(struct view v, const struct layout *l, int zoom);

/* The same, but larger by a percentage of what the zoom is now. A negative one
 * undoes the positive: 10 multiplies the zoom by 1.1, and -10 divides it. */
struct view view_zoom_by(struct view v, const struct layout *l, int percent);

bool view_equal(struct view a, struct view b);

/* Where the left of every page goes in the window, in pixels. Pages narrower
 * than the window are centred. */
int64_t view_left(struct view v, const struct layout *l);

/* Where the top of a page goes in the window, in pixels. It is negative once
 * the top is out of view. The number of pages gives the end of the document. */
int64_t view_top(struct view v, const struct layout *l, size_t page);

/* The page at the top of the window. There must be at least one page. */
size_t view_pageat(struct view v, const struct layout *l);

#endif
