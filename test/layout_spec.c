/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include "core/layout.h"
#include "invar.h"

/* Pages are kept tiny so that a mistake at an edge is hit almost every trial.
 */
#define MAX_PAGES  32
#define MAX_HEIGHT 8

static void free_layout(void *l) { layout_destroy(l); }

/* Draw up to MAX_PAGES heights into `heights`, store how many in `n`, and
 * return a layout with those pages appended. */
static INVAR_GENERATOR(struct layout *, gen_layout, int64_t *heights,
                       size_t *n) {
  struct layout *l = layout_init();
  invar_defer(ctx, free_layout, l);

  *n = invar_draw_range(ctx, 0, MAX_PAGES);
  for (size_t i = 0; i < *n; i++) {
    heights[i] = invar_draw_range(ctx, 1, MAX_HEIGHT);
    layout_append(l, heights[i]);
  }

  return l;
}

/* The height of a layout is the sum of the heights of its pages. */
INVAR_PROPERTY(height_is_sum) {
  int64_t        heights[MAX_PAGES];
  size_t         n;
  struct layout *l = gen_layout(ctx, heights, &n);

  int64_t sum = 0;
  for (size_t i = 0; i < n; i++)
    sum += heights[i];

  invar_note(ctx, "pages=%zu sum=%lld height=%lld", n, (long long)sum,
             (long long)layout_height(l));

  return layout_height(l) == sum;
}

/* Every unit of a page, from its first to its last, maps back to that page. */
INVAR_PROPERTY(pageat_finds_every_unit) {
  int64_t        heights[MAX_PAGES];
  size_t         n;
  struct layout *l = gen_layout(ctx, heights, &n);

  int64_t y = 0;
  for (size_t i = 0; i < n; i++)
    for (int64_t end = y + heights[i]; y < end; y++) {
      size_t got = layout_pageat(l, y);
      if (got != i) {
        invar_note(ctx, "pages=%zu y=%lld expected=%zu got=%zu", n,
                   (long long)y, i, got);
        return false;
      }
    }

  return true;
}

static const struct invar_property props[] = {
    INVAR_PROP(height_is_sum),
    INVAR_PROP(pageat_finds_every_unit),
    {0},
};

static const struct invar_specification spec = {
    .name  = "layout",
    .props = props,
};

INVAR_VERIFY(&spec)
