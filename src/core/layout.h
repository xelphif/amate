/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#ifndef LAYOUT_H
#define LAYOUT_H

#include <stddef.h>
#include <stdint.h>

struct layout {
  int64_t *edges;
  int64_t  width; // of every page, never 0
};

struct layout *layout_init(void);
void           layout_destroy(struct layout *l);

int64_t layout_height(const struct layout *l);
void    layout_append(struct layout *l, int64_t h);
size_t  layout_pageat(const struct layout *l, int64_t h);

#endif
