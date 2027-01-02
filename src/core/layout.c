/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include <assert.h>
#include <stdlib.h>

#include "layout.h"
#include "util.h"
#include "vec.h"

struct layout *layout_init(void) {
  struct layout *l = malloc(sizeof(struct layout));
  if (!l) die("failed to allocate layout struct");

  l->width = 1;
  l->edges = NULL;
  vec_push(l->edges, 0); // the top of the first page

  return l;
}

void layout_destroy(struct layout *l) {
  if (!l) return;

  vec_destroy(l->edges);
  free(l);
}

int64_t layout_height(const struct layout *l) {
  return l->edges[vec_len(l->edges) - 1];
}

void layout_append(struct layout *l, int64_t height) {
  assert(height > 0);
  vec_push(l->edges, layout_height(l) + height);
}

size_t layout_pageat(const struct layout *l, int64_t y) {
  assert(y >= 0 && y < layout_height(l));

  size_t i = 0;
  while (l->edges[i + 1] <= y) i++;

  return i;
}
