/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include <stdio.h>
#include <stdlib.h>

#include "core/layout.h"
#include "core/view.h"
#include "doc.h"
#include "util.h"
#include "win.h"

/* The zoom we start at: the width of a page in pixels. */
#define PAGE_WIDTH 800

/* Draw every page that is at least partly within the window. */
static void draw(struct win *w, struct doc *d, const struct layout *l,
                 struct view v) {
  int pages = doc_pages(d);
  int left  = view_left(v, l);

  win_begin(w);

  for (int i = layout_pageat(l, v.y); i < pages; i++) {
    int top = view_top(v, l, i);
    if (top >= v.height) break; // this page and the rest are below the window

    int height = view_top(v, l, i + 1) - top;

    uint32_t *buf = malloc(sizeof(uint32_t) * v.zoom * height);
    if (!buf) die("could not allocate image buffer");

    if (doc_render(d, i, buf, v.zoom, height))
      win_image(w, buf, v.zoom, height, left, top);

    free(buf);
  }

  win_end(w);
}

int main(int argc, char *argv[]) {
  if (argc != 2) {
    fprintf(stderr, "usage: %s file\n", argv[0]);
    return 1;
  }

  struct doc *d = doc_open(argv[1]);
  if (!d) return 1;

  int pages = doc_pages(d);

  struct layout *l = layout_init();
  if (!doc_size(d, 0, &l->width, NULL)) return 1;
  for (int i = 0; i < pages; i++) {
    int64_t w, h;
    if (!doc_size(d, i, &w, &h)) return 1;
    layout_append(l, h * l->width / w);
  }

  struct view v = {.zoom = PAGE_WIDTH};

  struct win *w = win_init();

  do {
    int width, height;
    win_size(w, &width, &height);

    bool redraw = false;

    if (v.width != width || v.height != height) {
      v.width  = width;
      v.height = height;
      v        = view_scroll(v, l, 0, 0);
      redraw   = true;
    }

    uint32_t sym;
    while (win_key(w, &sym)) {
      switch (sym) {
      case 'j':
        v      = view_scroll(v, l, 0, 60);
        redraw = true;
        break;
      case 'k':
        v      = view_scroll(v, l, 0, -60);
        redraw = true;
        break;
      }
    }

    if (redraw) draw(w, d, l, v);
  } while (win_wait(w));

  win_destroy(w);
  doc_destroy(d);
  layout_destroy(l);

  return 0;
}
