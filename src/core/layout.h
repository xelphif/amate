/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#ifndef LAYOUT_H
#define LAYOUT_H

#include <stddef.h>
#include <stdint.h>

/*
 * layout: where each page lies when they are stacked in a single column.
 *   Everything is in units of 1/64 of a point, measured from the top of the
 *   document. Page `i` runs from edges[i] up to, but not including, edges[i+1].
 */

struct layout {
  int64_t *edges; // starts with 0, then the bottom of each page
  int64_t  width; // of every page, never 0
};

/* An empty layout, with a width of 1 until the caller sets it. */
struct layout *layout_init(void);

/* Does nothing to NULL. */
void layout_destroy(struct layout *l);

/* The height of all the pages together, 0 if there are none. */
int64_t layout_height(const struct layout *l);

/* Add a page to the bottom. Its height must be above 0. */
void layout_append(struct layout *l, int64_t height);

/* Return the page at `y`, which must lie within the document. An edge belongs
 * to the page that starts there. */
size_t layout_pageat(const struct layout *l, int64_t y);

#endif
