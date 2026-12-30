/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include "core/layout.h"
#include "core/view.h"
#include "invar.h"

#define MAX_PAGES  16
#define MAX_SCROLL 4000

/* A page on paper is far wider in units than on screen in pixels. */
#define MAX_PAGE_WIDTH  80000
#define MAX_PAGE_HEIGHT 80000
#define MAX_ZOOM        8000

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

/* Draw a view of the top left corner of the document. A page may not have more
 * pixels than units across, or some pixels would have no unit of their own. */
static INVAR_GENERATOR(struct view, gen_view, const struct layout *l) {
  int64_t max = l->width < MAX_ZOOM ? l->width : MAX_ZOOM;

  return (struct view){
      .zoom   = invar_draw_range(ctx, 1, max),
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

  return (!free_x || view_left(back, l) == view_left(v, l)) &&
         (!free_y || view_top(back, l, 0) == view_top(v, l, 0));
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

/* Whatever view we ask for, we get one within the limits. A view that already
 * was is left exactly as it is, however the zoom rounds. */
INVAR_PROPERTY(clamp_only_changes_what_is_outside) {
  size_t         n;
  struct layout *l = gen_layout(ctx, &n);

  struct view v = {
      .x      = invar_draw_range(ctx, -MAX_POSITION, MAX_POSITION),
      .y      = invar_draw_range(ctx, -MAX_POSITION, MAX_POSITION),
      .zoom   = invar_draw_range(ctx, -MAX_ZOOM, MAX_ZOOM),
      .width  = invar_draw_range(ctx, 1, MAX_WINDOW),
      .height = invar_draw_range(ctx, 1, MAX_WINDOW),
  };
  struct view c = view_clamp(v, l);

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

  if (c.zoom != clamp(v.zoom, 1, l->width)) return false;
  if (c.x < 0 || x > limit_x || c.y < 0 || y > limit_y) return false;

  /* We may only have moved if we were outside, and then only to the limit. */
  int64_t was_x = v.x * c.zoom / l->width, was_y = v.y * c.zoom / l->width;

  bool in_x = v.x >= 0 && was_x <= limit_x && limit_x > 0;
  bool in_y = v.y >= 0 && was_y <= limit_y && limit_y > 0;

  return (in_x ? c.x == v.x : x == (v.x < 0 ? 0 : limit_x)) &&
         (in_y ? c.y == v.y : y == (v.y < 0 ? 0 : limit_y)) &&
         view_equal(view_clamp(c, l), c);
}

static const struct invar_property props[] = {
    INVAR_PROP(zoom_is_exact),
    INVAR_PROP(scroll_matches_model),
    INVAR_PROP(scroll_is_undone),
    INVAR_PROP(scroll_only_moves),
    INVAR_PROP(pages_keep_their_height),
    INVAR_PROP(clamp_only_changes_what_is_outside),
    {0},
};

static const struct invar_specification spec = {
    .name  = "view",
    .props = props,
};

INVAR_VERIFY(&spec)
