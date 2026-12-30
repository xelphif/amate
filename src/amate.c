/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include <stdio.h>
#include <stdlib.h>

#include "doc.h"
#include "win.h"

/* Width of the page in pixels, until we have a view to decide it. */
#define PAGE_WIDTH 800

/* Draw a page at `width` pixels wide, and store the height that keeps its
 * proportions. Returns an image for the caller to free, or NULL on failure. */
static uint32_t *page_draw(struct doc *d, int number, int width, int *height) {
  int64_t w, h; // in page units, unlike `width` and `height`
  if (!doc_size(d, number, &w, &h)) return NULL;

  *height = width * h / w;

  uint32_t *pixels = malloc(sizeof *pixels * width * *height);
  if (!pixels) return NULL;

  if (!doc_render(d, number, pixels, width, *height)) {
    free(pixels);
    return NULL;
  }

  return pixels;
}

int main(int argc, char *argv[]) {
  if (argc != 2) {
    fprintf(stderr, "usage: %s file\n", argv[0]);
    return 1;
  }

  struct doc *d = doc_open(argv[1]);
  if (!d) return 1;

  int       height;
  uint32_t *pixels = page_draw(d, 0, PAGE_WIDTH, &height);

  doc_destroy(d);
  if (!pixels) return 1;

  struct win *w = win_init();

  int last_width = 0, last_height = 0;

  do {
    int win_width, win_height;
    win_size(w, &win_width, &win_height);

    if (win_width != last_width || win_height != last_height) {
      last_width  = win_width;
      last_height = win_height;

      win_begin(w);
      win_image(w, pixels, PAGE_WIDTH, height, 0, 0);
      win_end(w);
    }
  } while (win_wait(w));

  win_destroy(w);
  free(pixels);

  return 0;
}
