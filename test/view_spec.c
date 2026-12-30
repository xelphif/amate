/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include <stdlib.h>

#include "core/layout.h"
#include "core/view.h"
#include "invar.h"

#define MAX_PAGES  16
#define MAX_SCROLL 4000

/* A page on paper is far wider in units than on screen in pixels. */
#define MAX_PAGE_WIDTH  80000
#define MAX_PAGE_HEIGHT 80000

#define MAX_WINDOW 4000

/* Further than the end of any document. */
#define MAX_POSITION 2000000

static void free_layout(void *l) { layout_destroy(l); }

static int64_t clamp(int64_t x, int64_t lo, int64_t hi) {
  return x < lo ? lo : x > hi ? hi : x;
}

/* Draw a document of at least one page, and store how many in `n`. */
static INVAR_GENERATOR(struct layout *, gen_layout, size_t *n) {
  struct layout *l = layout_init();
  invar_defer(ctx, free_layout, l);

  l->width = invar_draw_range(ctx, 1, MAX_PAGE_WIDTH);

  *n = invar_draw_range(ctx, 1, MAX_PAGES);
  for (size_t i = 0; i < *n; i++)
    layout_append(l, invar_draw_range(ctx, 1, MAX_PAGE_HEIGHT));

  return l;
}

/* Draw a zoom within the limits. A page may not have more pixels than units
 * across, or some pixels would have no unit of their own. */
static INVAR_GENERATOR(int, gen_zoom, const struct layout *l) {
  return invar_draw_range(ctx, clamp(VIEW_ZOOM_MIN, 1, l->width),
                          clamp(VIEW_ZOOM_MAX, 1, l->width));
}

/* Draw a view of the top left corner of the document. */
static INVAR_GENERATOR(struct view, gen_view, const struct layout *l) {
  return (struct view){
      .zoom   = gen_zoom(ctx, l),
      .width  = invar_draw_range(ctx, 1, MAX_WINDOW),
      .height = invar_draw_range(ctx, 1, MAX_WINDOW),
  };
}

/* Draw a distance to scroll, in either direction. */
static INVAR_GENERATOR(int, gen_scroll) {
  int pixels = invar_draw_range(ctx, 0, MAX_SCROLL);

  return invar_draw_bool(ctx) ? -pixels : pixels;
}

/* A page is drawn as wide as the zoom asks for. We can only see heights, so we
 * measure a square page: it must be exactly `zoom` pixels tall. */
INVAR_PROPERTY(zoom_is_exact) {
  struct layout *l = layout_init();
  invar_defer(ctx, free_layout, l);

  l->width = invar_draw_range(ctx, 1, MAX_PAGE_WIDTH);
  layout_append(l, l->width);

  struct view v = gen_view(ctx, l);

  invar_note(ctx, "page width=%lld zoom=%d top=%lld end=%lld",
             (long long)l->width, v.zoom, (long long)view_top(v, l, 0),
             (long long)view_top(v, l, 1));

  return view_top(v, l, 0) == 0 && view_top(v, l, 1) == v.zoom;
}

/* Scrolling matches a model which only counts pixels: how far we are from the
 * top left corner, between 0 and where the end of the document meets the end of
 * the window. A page narrower than the window sits in the middle of it. */
INVAR_PROPERTY(scroll_matches_model) {
  size_t         n;
  struct layout *l = gen_layout(ctx, &n);
  struct view    v = gen_view(ctx, l);

  int64_t end     = view_top(v, l, n);
  int64_t limit_x = v.zoom > v.width ? v.zoom - v.width : 0;
  int64_t limit_y = end > v.height ? end - v.height : 0;
  int64_t margin  = v.zoom < v.width ? (v.width - v.zoom) / 2 : 0;
  int64_t x = 0, y = 0;

  for (int i = invar_draw_range(ctx, 0, 20); i > 0; i--) {
    int dx = gen_scroll(ctx), dy = gen_scroll(ctx);

    x = clamp(x + dx, 0, limit_x);
    y = clamp(y + dy, 0, limit_y);
    v = view_scroll(v, l, dx, dy);

    int64_t left = view_left(v, l), top = view_top(v, l, 0);

    if (left != margin - x || top != -y) {
      invar_note(ctx,
                 "page width=%lld zoom=%d window=%dx%d document=%lld "
                 "scrolled=%d,%d expected=%lld,%lld got=%lld,%lld",
                 (long long)l->width, v.zoom, v.width, v.height, (long long)end,
                 dx, dy, (long long)(margin - x), (long long)-y,
                 (long long)left, (long long)top);
      return false;
    }
  }

  return true;
}

/* Scrolling back undoes a scroll which did not reach an end. */
INVAR_PROPERTY(scroll_is_undone) {
  size_t         n;
  struct layout *l = gen_layout(ctx, &n);
  struct view    v =
      view_scroll(gen_view(ctx, l), l, gen_scroll(ctx), gen_scroll(ctx));

  int         dx = gen_scroll(ctx), dy = gen_scroll(ctx);
  struct view there = view_scroll(v, l, dx, dy);
  struct view back  = view_scroll(there, l, -dx, -dy);

  bool free_x = view_left(there, l) == view_left(v, l) - dx;
  bool free_y = view_top(there, l, 0) == view_top(v, l, 0) - dy;

  return (!free_x || view_left(back, l) == view_left(v, l))
      && (!free_y || view_top(back, l, 0) == view_top(v, l, 0));
}

/* Scrolling never changes the zoom or the size of the window. */
INVAR_PROPERTY(scroll_only_moves) {
  size_t         n;
  struct layout *l = gen_layout(ctx, &n);
  struct view    v = gen_view(ctx, l);
  struct view    s = view_scroll(v, l, gen_scroll(ctx), gen_scroll(ctx));

  return s.zoom == v.zoom && s.width == v.width && s.height == v.height;
}

/* A page is as tall wherever we are in the document, so we may scroll without
 * drawing it again. Pages are in order, none starting before the last one. */
INVAR_PROPERTY(pages_keep_their_height) {
  size_t         n;
  struct layout *l = gen_layout(ctx, &n);
  struct view    v = gen_view(ctx, l);
  struct view    s = view_scroll(v, l, gen_scroll(ctx), gen_scroll(ctx));

  for (size_t i = 0; i < n; i++) {
    int64_t before = view_top(v, l, i + 1) - view_top(v, l, i);
    int64_t after  = view_top(s, l, i + 1) - view_top(s, l, i);

    if (before < 0 || before != after) {
      invar_note(ctx, "page=%zu height before=%lld after=%lld", i,
                 (long long)before, (long long)after);
      return false;
    }
  }

  return true;
}

/* Resizing brings a view back within its limits, so one which already is stays
 * the same when we resize it to the size it has. */
static bool is_within_limits(struct view v, const struct layout *l) {
  return view_equal(view_resize(v, l, v.width, v.height), v);
}

/* Whatever view we ask for, we get one within the limits. A view that already
 * was is left exactly as it is, however the zoom rounds. */
INVAR_PROPERTY(clamp_only_changes_what_is_outside) {
  size_t         n;
  struct layout *l = gen_layout(ctx, &n);

  struct view v = {
      .x      = invar_draw_range(ctx, -MAX_POSITION, MAX_POSITION),
      .y      = invar_draw_range(ctx, -MAX_POSITION, MAX_POSITION),
      .zoom   = invar_draw_range(ctx, -2 * VIEW_ZOOM_MAX, 2 * VIEW_ZOOM_MAX),
      .width  = invar_draw_range(ctx, 1, MAX_WINDOW),
      .height = invar_draw_range(ctx, 1, MAX_WINDOW),
  };
  struct view c = view_resize(v, l, v.width, v.height);

  int64_t end     = view_top(c, l, n) - view_top(c, l, 0);
  int64_t limit_x = c.zoom > c.width ? c.zoom - c.width : 0;
  int64_t limit_y = end > c.height ? end - c.height : 0;

  /* Where a position is on the screen, in pixels from the top left corner. */
  int64_t x = c.x * c.zoom / l->width, y = c.y * c.zoom / l->width;

  invar_note(ctx,
             "page width=%lld document=%lld window=%dx%d "
             "zoom=%d,%d x=%lld,%lld y=%lld,%lld",
             (long long)l->width, (long long)end, v.width, v.height, v.zoom,
             c.zoom, (long long)v.x, (long long)c.x, (long long)v.y,
             (long long)c.y);

  int64_t zoom = clamp(v.zoom, VIEW_ZOOM_MIN, VIEW_ZOOM_MAX);

  if (c.zoom != clamp(zoom, 1, l->width)) return false;
  if (c.x < 0 || x > limit_x || c.y < 0 || y > limit_y) return false;

  /* We may only have moved if we were outside, and then only to the limit. */
  int64_t was_x = v.x * c.zoom / l->width, was_y = v.y * c.zoom / l->width;

  bool in_x = v.x >= 0 && was_x <= limit_x && limit_x > 0;
  bool in_y = v.y >= 0 && was_y <= limit_y && limit_y > 0;

  return (in_x ? c.x == v.x : x == (v.x < 0 ? 0 : limit_x))
      && (in_y ? c.y == v.y : y == (v.y < 0 ? 0 : limit_y))
      && is_within_limits(c, l);
}

/* Draw a view of anywhere in the document. */
static INVAR_GENERATOR(struct view, gen_place, const struct layout *l) {
  struct view v = gen_view(ctx, l);

  v.x = invar_draw_range(ctx, 0, l->width);
  v.y = invar_draw_range(ctx, 0, layout_height(l));

  return view_resize(v, l, v.width, v.height);
}

/* Whether some of the document is out of view on both sides, so that no limit
 * has decided where we are. */
static bool is_free_x(struct view v, const struct layout *l) {
  return view_left(v, l) < 0 && view_left(v, l) + v.zoom > v.width;
}

static bool is_free_y(struct view v, const struct layout *l, size_t n) {
  return view_top(v, l, 0) < 0 && view_top(v, l, n) > v.height;
}

/* What is in the middle of the window stays there, give or take the two pixels
 * that rounding may cost at each zoom. */
INVAR_PROPERTY(zoom_keeps_the_middle) {
  size_t         n;
  struct layout *l = gen_layout(ctx, &n);
  struct view    v = gen_place(ctx, l);
  struct view    z = view_zoom(v, l, gen_zoom(ctx, l));

  /* How far the middle is from the top left of the document. Each is scaled by
   * the zoom of the other, so that we may compare them without dividing. */
  int64_t vx = (v.width / 2 - view_left(v, l)) * z.zoom;
  int64_t zx = (z.width / 2 - view_left(z, l)) * v.zoom;
  int64_t vy = (v.height / 2 - view_top(v, l, 0)) * z.zoom;
  int64_t zy = (z.height / 2 - view_top(z, l, 0)) * v.zoom;

  int64_t slack = 2 * ((int64_t)v.zoom + z.zoom);

  bool free_x = is_free_x(v, l) && is_free_x(z, l);
  bool free_y = is_free_y(v, l, n) && is_free_y(z, l, n);

  invar_note(ctx, "page width=%lld zoom=%d,%d window=%dx%d off by %lld,%lld",
             (long long)l->width, v.zoom, z.zoom, v.width, v.height,
             (long long)(zx - vx), (long long)(zy - vy));

  return (!free_x || llabs(zx - vx) <= slack)
      && (!free_y || llabs(zy - vy) <= slack);
}

/* A page that fits in the window grows and shrinks around its own middle. */
INVAR_PROPERTY(zoom_keeps_a_page_centred) {
  size_t         n;
  struct layout *l = gen_layout(ctx, &n);
  struct view    v = gen_view(ctx, l);
  struct view    z = view_zoom(v, l, gen_zoom(ctx, l));

  if (v.zoom >= v.width) return true;

  /* Twice how far the middle of the page is from the middle of the window. */
  int64_t off = 2 * view_left(z, l) + z.zoom - z.width;

  invar_note(ctx, "page width=%lld zoom=%d,%d window=%d off by %lld/2",
             (long long)l->width, v.zoom, z.zoom, v.width, (long long)off);

  return llabs(off) <= 4;
}

/* Zooming back returns to exactly the same place, so that it never drifts. */
INVAR_PROPERTY(zoom_is_undone) {
  size_t         n;
  struct layout *l     = gen_layout(ctx, &n);
  struct view    v     = gen_place(ctx, l);
  struct view    there = view_zoom(v, l, gen_zoom(ctx, l));
  struct view    back  = view_zoom(there, l, v.zoom);

  bool free_x = is_free_x(v, l) && is_free_x(there, l);
  bool free_y = is_free_y(v, l, n) && is_free_y(there, l, n);

  return back.zoom == v.zoom && (!free_x || back.x == v.x)
      && (!free_y || back.y == v.y);
}

/* Zooming in by some steps and out by as many returns to the same zoom, unless
 * we reached the limit on the way. */
INVAR_PROPERTY(zoom_steps_are_undone) {
  size_t         n;
  struct layout *l = gen_layout(ctx, &n);
  struct view    v = gen_view(ctx, l);

  int percent = invar_draw_range(ctx, 1, 100);
  int steps   = invar_draw_range(ctx, 1, 10);

  struct view z = v;
  for (int i = 0; i < steps; i++) z = view_zoom_by(z, l, percent);
  if (z.zoom == clamp(VIEW_ZOOM_MAX, 1, l->width)) return true;

  int most = z.zoom;
  for (int i = 0; i < steps; i++) z = view_zoom_by(z, l, -percent);

  invar_note(ctx, "percent=%d steps=%d zoom=%d,%d,%d", percent, steps, v.zoom,
             most, z.zoom);

  return z.zoom == v.zoom;
}

/* The first page is as high as it goes, or the last page as low. */
INVAR_PROPERTY(goto_reaches_the_ends) {
  size_t         n;
  struct layout *l = gen_layout(ctx, &n);
  struct view    v = gen_place(ctx, l);

  struct view top    = view_goto_top(v, l);
  struct view bottom = view_goto_bottom(v, l);

  bool fits = view_top(top, l, n) <= v.height;

  return view_top(top, l, 0) == 0
      && (fits ? view_top(bottom, l, 0) == 0
               : view_top(bottom, l, n) == v.height);
}

/* The page we are on starts at or above the top of the window, and ends at or
 * below it. */
INVAR_PROPERTY(pageat_is_at_the_top) {
  size_t         n;
  struct layout *l = gen_layout(ctx, &n);
  struct view    v = gen_place(ctx, l);
  size_t         i = view_pageat(v, l);

  return i < n && view_top(v, l, i) <= 0 && view_top(v, l, i + 1) >= 0;
}

/* Any change to a view leaves it within its limits, ready for the next one. */
INVAR_PROPERTY(changes_stay_within_limits) {
  size_t         n;
  struct layout *l = gen_layout(ctx, &n);
  struct view    v = gen_place(ctx, l);

  int width   = invar_draw_range(ctx, 1, MAX_WINDOW);
  int height  = invar_draw_range(ctx, 1, MAX_WINDOW);
  int zoom    = invar_draw_range(ctx, 0, 2 * VIEW_ZOOM_MAX);
  int percent = invar_draw_range(ctx, -100, 100);

  return is_within_limits(view_resize(v, l, width, height), l)
      && is_within_limits(view_scroll(v, l, gen_scroll(ctx), gen_scroll(ctx)),
                          l)
      && is_within_limits(view_goto_top(v, l), l)
      && is_within_limits(view_goto_bottom(v, l), l)
      && is_within_limits(view_zoom(v, l, zoom), l)
      && is_within_limits(view_zoom_by(v, l, percent), l);
}

static const struct invar_property props[] = {
    INVAR_PROP(zoom_is_exact),
    INVAR_PROP(scroll_matches_model),
    INVAR_PROP(scroll_is_undone),
    INVAR_PROP(scroll_only_moves),
    INVAR_PROP(pages_keep_their_height),
    INVAR_PROP(clamp_only_changes_what_is_outside),
    INVAR_PROP(zoom_keeps_the_middle),
    INVAR_PROP(zoom_keeps_a_page_centred),
    INVAR_PROP(zoom_is_undone),
    INVAR_PROP(zoom_steps_are_undone),
    INVAR_PROP(goto_reaches_the_ends),
    INVAR_PROP(pageat_is_at_the_top),
    INVAR_PROP(changes_stay_within_limits),
    {0},
};

static const struct invar_specification spec = {
    .name  = "view",
    .props = props,
};

INVAR_VERIFY(&spec)
