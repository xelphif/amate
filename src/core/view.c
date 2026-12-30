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

/* The nearest position to `units` that is from 0 to `upper` pixels along. Below
 * 0, `upper` means that everything fits in the window. A position that is
 * already within the limits is kept as it is, since rounding it to a pixel each
 * time the zoom changes would add up. */
static int64_t limit(struct view v, const struct layout *l, int64_t units,
                     int64_t upper) {
  if (units < 0 || upper <= 0) return 0;
  if (to_pixels(v, l, units) > upper) return to_units(v, l, upper);

  return units;
}

struct view view_clamp(struct view v, const struct layout *l) {
  /* The limits below depend on the zoom, so it comes first. */
  if (v.zoom > l->width) v.zoom = l->width;
  if (v.zoom < 1) v.zoom = 1;

  int64_t end = to_pixels(v, l, layout_height(l));

  v.x = limit(v, l, v.x, v.zoom - v.width);
  v.y = limit(v, l, v.y, end - v.height);

  return v;
}

/* We work in whole pixels, since rounding each step to units would add up. */
struct view view_scroll(struct view v, const struct layout *l, int dx, int dy) {
  v.x = to_units(v, l, to_pixels(v, l, v.x) + dx);
  v.y = to_units(v, l, to_pixels(v, l, v.y) + dy);

  return view_clamp(v, l);
}

bool view_equal(struct view a, struct view b) {
  return a.x == b.x && a.y == b.y && a.zoom == b.zoom && a.width == b.width &&
         a.height == b.height;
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
