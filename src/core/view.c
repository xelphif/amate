/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include <stdlib.h>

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

/* The nearest zoom that we can draw. The width comes last and wins, or a pixel
 * could be less than one unit. */
static int limit_zoom(const struct layout *l, int zoom) {
  if (zoom < VIEW_ZOOM_MIN) zoom = VIEW_ZOOM_MIN;
  if (zoom > VIEW_ZOOM_MAX) zoom = VIEW_ZOOM_MAX;
  if (zoom > l->width) zoom = l->width;

  return zoom;
}

/* Bring a view back within its limits, after changing any part of it. How far
 * it may go depends on the zoom, so that comes first. */
static struct view clamp(struct view v, const struct layout *l) {
  v.zoom = limit_zoom(l, v.zoom);

  int64_t end = to_pixels(v, l, layout_height(l));

  v.x = limit(v, l, v.x, v.zoom - v.width);
  v.y = limit(v, l, v.y, end - v.height);

  return v;
}

struct view view_resize(struct view v, const struct layout *l, int width,
                        int height) {
  v.width  = width;
  v.height = height;

  return clamp(v, l);
}

/* We work in whole pixels, since rounding each step to units would add up. */
struct view view_scroll(struct view v, const struct layout *l, int dx, int dy) {
  v.x = to_units(v, l, to_pixels(v, l, v.x) + dx);
  v.y = to_units(v, l, to_pixels(v, l, v.y) + dy);

  return clamp(v, l);
}

struct view view_goto_top(struct view v, const struct layout *l) {
  v.y = 0;

  return clamp(v, l);
}

struct view view_goto_bottom(struct view v, const struct layout *l) {
  v.y = layout_height(l); // past the limit, which brings it back

  return clamp(v, l);
}

/* Half a window covers less paper the further we zoom in. We go down half a
 * window at the old zoom to find the middle, then back up half at the new. */
struct view view_zoom(struct view v, const struct layout *l, int zoom) {
  int64_t x = v.x + to_units(v, l, v.width / 2);
  int64_t y = v.y + to_units(v, l, v.height / 2);

  /* A page narrower than the window is centred in it, wherever `x` is. */
  if (v.zoom < v.width) x = l->width / 2;

  v.zoom = limit_zoom(l, zoom); // the zoom we get, not the one we asked for

  v.x = x - to_units(v, l, v.width / 2);
  v.y = y - to_units(v, l, v.height / 2);

  return clamp(v, l);
}

/* Adding half of what we divide by rounds to the nearest pixel. Rounding down
 * would lose a little of the zoom each time, in both directions. */
struct view view_zoom_by(struct view v, const struct layout *l, int percent) {
  int scale = 100 + abs(percent);
  int zoom  = percent < 0 ? (v.zoom * 100 + scale / 2) / scale
                          : (v.zoom * scale + 50) / 100;

  return view_zoom(v, l, zoom);
}

bool view_equal(struct view a, struct view b) {
  return a.x == b.x && a.y == b.y && a.zoom == b.zoom && a.width == b.width
      && a.height == b.height;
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

size_t view_pageat(struct view v, const struct layout *l) {
  return layout_pageat(l, v.y);
}
