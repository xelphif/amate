/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include <stdlib.h>

#include "view.h"

/*
 * A page is layout->width units wide on the paper and zoom pixels wide on the
 * screen, which gives the scale for both directions. One pixel is at least one
 * unit, so rounding down to pixels and up to units returns the same pixel.
 */

static int64_t to_pixels(struct view v, int64_t units) {
  return units * v.zoom / v.layout->width;
}

static int64_t to_units(struct view v, int64_t pixels) {
  return (pixels * v.layout->width + v.zoom - 1) / v.zoom;
}

/* The nearest position to `units` that is from 0 to `upper` pixels along. Below
 * 0, `upper` means that everything fits in the window. A position that is
 * already within the limits is kept as it is, since rounding it to a pixel each
 * time the zoom changes would add up. */
static int64_t limit(struct view v, int64_t units, int64_t upper) {
  if (units < 0 || upper <= 0) return 0;
  if (to_pixels(v, units) > upper) return to_units(v, upper);

  return units;
}

/* The nearest zoom that we can draw. The width comes last and wins, or a pixel
 * could be less than one unit. */
static int limit_zoom(struct view v, int zoom) {
  if (zoom < VIEW_ZOOM_MIN) zoom = VIEW_ZOOM_MIN;
  if (zoom > VIEW_ZOOM_MAX) zoom = VIEW_ZOOM_MAX;
  if (zoom > v.layout->width) zoom = v.layout->width;

  return zoom;
}

/* Bring a view back within its limits, after changing any part of it. How far
 * it may go depends on the zoom, so that comes first. */
static struct view clamp(struct view v) {
  v.zoom = limit_zoom(v, v.zoom);

  int64_t end = to_pixels(v, layout_height(v.layout));

  v.x = limit(v, v.x, v.zoom - v.width);
  v.y = limit(v, v.y, end - v.height);

  return v;
}

struct view view_resize(struct view v, int width, int height) {
  v.width  = width;
  v.height = height;

  return clamp(v);
}

/* We work in whole pixels, since rounding each step to units would add up. */
struct view view_scroll(struct view v, int dx, int dy) {
  v.x = to_units(v, to_pixels(v, v.x) + dx);
  v.y = to_units(v, to_pixels(v, v.y) + dy);

  return clamp(v);
}

struct view view_goto_top(struct view v) {
  v.y = 0;

  return clamp(v);
}

struct view view_goto_bottom(struct view v) {
  v.y = layout_height(v.layout); // past the limit, which brings it back

  return clamp(v);
}

/* Half a window covers less paper the further we zoom in. We go down half a
 * window at the old zoom to find the middle, then back up half at the new. */
struct view view_zoom(struct view v, int zoom) {
  int64_t x = v.x + to_units(v, v.width / 2);
  int64_t y = v.y + to_units(v, v.height / 2);

  /* A page narrower than the window is centred in it, wherever `x` is. */
  if (v.zoom < v.width) x = v.layout->width / 2;

  v.zoom = limit_zoom(v, zoom); // the zoom we get, not the one we asked for

  v.x = x - to_units(v, v.width / 2);
  v.y = y - to_units(v, v.height / 2);

  return clamp(v);
}

/* Adding half of what we divide by rounds to the nearest pixel. Rounding down
 * would lose a little of the zoom each time, in both directions. */
struct view view_zoom_by(struct view v, int percent) {
  int scale = 100 + abs(percent);
  int zoom  = percent < 0 ? (v.zoom * 100 + scale / 2) / scale
                          : (v.zoom * scale + 50) / 100;

  return view_zoom(v, zoom);
}

bool view_equal(struct view a, struct view b) {
  return a.layout == b.layout && a.x == b.x && a.y == b.y && a.zoom == b.zoom
      && a.width == b.width && a.height == b.height;
}

size_t view_pageat(struct view v) { return layout_pageat(v.layout, v.y); }

/* Convert each edge before subtracting, or the height of a page would vary by a
 * pixel as it moves. */
struct rect view_rect(struct view v, size_t page) {
  int64_t top    = to_pixels(v, v.layout->edges[page]);
  int64_t bottom = to_pixels(v, v.layout->edges[page + 1]);

  return (struct rect){
      .x      = v.zoom < v.width ? (v.width - v.zoom) / 2 : -to_pixels(v, v.x),
      .y      = top - to_pixels(v, v.y),
      .width  = v.zoom,
      .height = bottom - top,
  };
}
