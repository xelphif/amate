/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include "view.h"

/*
 * A page is l->width units wide on the paper and v.zoom pixels wide on the
 * screen, which gives the scale for both directions. One pixel is at least one
 * unit, so rounding down to pixels and up to units returns the same pixel.
 */

static int64_t to_pixels(struct view v, const struct layout *l, int64_t units) {
  return units * v.zoom / l->width;
}

static int64_t to_units(struct view v, const struct layout *l, int64_t pixels) {
  return (pixels * l->width + v.zoom - 1) / v.zoom;
}

/* Limit `n` to between 0 and `upper`. Below 0, `upper` means that everything
 * fits in the window, so 0 comes last and wins. */
static int64_t bound(int64_t n, int64_t upper) {
  if (n > upper) n = upper;
  if (n < 0) n = 0;

  return n;
}

/* We work in whole pixels, since rounding each step to units would add up. */
struct view view_scroll(struct view v, const struct layout *l, int dx, int dy) {
  int64_t x = to_pixels(v, l, v.x) + dx;
  int64_t y = to_pixels(v, l, v.y) + dy;

  int64_t end = to_pixels(v, l, layout_height(l));

  v.x = to_units(v, l, bound(x, v.zoom - v.width));
  v.y = to_units(v, l, bound(y, end - v.height));

  return v;
}

int64_t view_left(struct view v, const struct layout *l) {
  if (v.zoom < v.width) return (v.width - v.zoom) / 2;

  return -to_pixels(v, l, v.x);
}

/* Convert before subtracting, or the height of a page would vary by a pixel as
 * it moves. */
int64_t view_top(struct view v, const struct layout *l, size_t page) {
  return to_pixels(v, l, l->edges[page]) - to_pixels(v, l, v.y);
}
