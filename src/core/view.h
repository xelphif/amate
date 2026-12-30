/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#ifndef VIEW_H
#define VIEW_H

#include <stddef.h>
#include <stdint.h>

#include "layout.h"

/*
 * view: the part of a layout that the window shows.
 *   Positions on the paper are in units, as in layout.h, so that they survive a
 *   change of zoom. Anything on the screen is in pixels. Both grow to the right
 *   and downwards.
 */

struct view {
  int64_t x, y;          // top left of the window on the paper, in units
  int     zoom;          // width of a page in pixels, from 1 to layout's width
  int     width, height; // of the window, in pixels
};

/* Move the window over the paper by a number of pixels, stopping at the ends.
 * Moving by 0 brings the view back within them after a resize or a zoom. */
struct view view_scroll(struct view v, const struct layout *l, int dx, int dy);

/* Where the left of every page goes in the window, in pixels. Pages narrower
 * than the window are centred. */
int64_t view_left(struct view v, const struct layout *l);

/* Where the top of a page goes in the window, in pixels. It is negative once
 * the top is out of view. The number of pages gives the end of the document. */
int64_t view_top(struct view v, const struct layout *l, size_t page);

#endif
