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

/* How far a key scrolls, in pixels. */
#define SCROLL 60

/* How much a key zooms, in percent. */
#define ZOOM_STEP 10

/* Draw every page that is at least partly within the window. */
static void draw(struct win *w, struct doc *d, struct view v) {
  win_begin(w);

  for (int i = view_pageat(v); i < doc_pages(d); i++) {
    struct rect r = view_rect(v, i);
    if (r.y >= v.height) break; // this page and the rest are below the window

    uint32_t *buf = malloc(sizeof *buf * r.width * r.height);
    if (!buf) die("could not allocate image buffer");

    /* A page that cannot be drawn is left as background. */
    if (doc_render(d, i, buf, r.width, r.height))
      win_image(w, buf, r.width, r.height, r.x, r.y);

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

  /* The column is as wide as the first page. Any other page is stretched to the
   * same width, so its height is stretched to match. */
  struct layout *l = layout_init();
  if (!doc_size(d, 0, &l->width, NULL)) return 1;
  for (int i = 0; i < pages; i++) {
    int64_t w, h;
    if (!doc_size(d, i, &w, &h)) return 1;
    layout_append(l, h * l->width / w);
  }

  /* No window is 0 by 0, so the first resize makes a difference and we draw. */
  struct view v = {.layout = l, .zoom = PAGE_WIDTH};

  struct win *w = win_init();

  do {
    int width, height;
    win_size(w, &width, &height);

    /* Every change goes into `next`, so that we draw at most once for all the
     * keys that arrived together. */
    struct view next = view_resize(v, width, height);

    uint32_t sym;
    while (win_key(w, &sym)) {
      switch (sym) {
      case 'q': goto quit;
      case 'j': next = view_scroll(next, 0, SCROLL); break;
      case 'k': next = view_scroll(next, 0, -SCROLL); break;
      case 'h': next = view_scroll(next, -SCROLL, 0); break;
      case 'l': next = view_scroll(next, SCROLL, 0); break;
      case 'd': next = view_scroll(next, 0, next.height / 2); break;
      case 'u': next = view_scroll(next, 0, -next.height / 2); break;
      case 'g': next = view_goto_top(next); break;
      case 'G': next = view_goto_bottom(next); break;
      case '+': next = view_zoom_by(next, ZOOM_STEP); break;
      case '-': next = view_zoom_by(next, -ZOOM_STEP); break;
      case '=': next = view_zoom(next, PAGE_WIDTH); break;
      }
    }

    if (!view_equal(next, v)) {
      v = next;
      draw(w, d, v);
    }
  } while (win_wait(w));

quit:
  win_destroy(w);
  doc_destroy(d);
  layout_destroy(l);

  return 0;
}
