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

static const struct invar_property props[] = {
    INVAR_PROP(zoom_is_exact),           INVAR_PROP(scroll_matches_model),
    INVAR_PROP(scroll_is_undone),        INVAR_PROP(scroll_only_moves),
    INVAR_PROP(pages_keep_their_height), {0},
};

static const struct invar_specification spec = {
    .name  = "view",
    .props = props,
};

INVAR_VERIFY(&spec)
