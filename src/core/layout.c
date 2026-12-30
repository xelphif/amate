/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include "layout.h"
#include "util.h"
#include "vec.h"

#include <assert.h>
#include <stdlib.h>

/* Allocate layout and initialize edge array with first 0 edge. */
struct layout *layout_init(void) {
  struct layout *l = malloc(sizeof(struct layout));

  if (!l) die("failed to allocate layout struct");

  l->width = 1;
  l->edges = NULL;
  vec_push(l->edges, 0); // push first edge and initialize vector

  return l;
}

void layout_destroy(struct layout *l) {
  vec_destroy(l->edges);
  free(l);
}

int64_t layout_height(const struct layout *l) {
  return l->edges[vec_len(l->edges) - 1];
}

/* Append new page height to layout. */
void layout_append(struct layout *l, int64_t h) {
  assert(h > 0);
  vec_push(l->edges, layout_height(l) + h);
}

/* Search for height within the layout. */
size_t layout_pageat(const struct layout *l, int64_t h) {
  assert(h >= 0 && h < layout_height(l));

  size_t i = 0;
  while (l->edges[i + 1] <= h)
    i++;

  return i;
}
