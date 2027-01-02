/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include "core/view.h"
#include "reader.h"
#include "win.h"

/* The zoom we start at: the width of a page in pixels. */
#define PAGE_WIDTH 800

/* How far a key scrolls, in pixels. */
#define SCROLL 60

/* How much a key zooms, in percent. */
#define ZOOM_STEP 10

int main(int argc, char *argv[]) {
  struct reader r = reader_init();

  if (argc == 2 && !reader_open(&r, argv[1], PAGE_WIDTH)) {
    reader_destroy(&r);
    return 1;
  }

  do {
    int width, height;
    win_size(r.win, &width, &height);

    /* Every change goes into `next`, so that we draw at most once for all the
     * keys that arrived together. */
    struct view next = view_resize(r.view, width, height);

    uint32_t sym;
    while (win_key(r.win, &sym)) {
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

    if (!view_equal(next, r.view)) {
      r.view = next;
      reader_render(&r);
    }
  } while (win_wait(r.win));

quit:
  reader_destroy(&r);

  return 0;
}
