/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include <locale.h>

#include "core/view.h"
#include "reader.h"
#include "script.h"
#include "win.h"

/* The zoom we start at: the width of a page in pixels. */
#define PAGE_WIDTH 800

/* How far a key scrolls, in pixels. */
#define SCROLL 60

/* How much a key zooms, in percent. */
#define ZOOM_STEP 10

int main(int argc, char *argv[]) {
  setlocale(LC_ALL, ""); // or Guile prints anything beyond ASCII as `?`

  struct reader r = reader_init();

  /* If this fails, the error is printed and we carry on without it. */
  script_init(&r);
  script_load("init.scm");

  if (argc == 2 && !reader_open(&r, argv[1], PAGE_WIDTH)) {
    reader_destroy(&r);
    return 1;
  }

  do {
    int width, height;
    win_size(r.win, &width, &height);
    r.view = view_resize(r.view, width, height);

    uint32_t sym;
    while (win_key(r.win, &sym)) {
      switch (sym) {
      case 'q': goto quit;
      case 'j': r.view = view_scroll(r.view, 0, SCROLL); break;
      case 'k': r.view = view_scroll(r.view, 0, -SCROLL); break;
      case 'h': r.view = view_scroll(r.view, -SCROLL, 0); break;
      case 'l': r.view = view_scroll(r.view, SCROLL, 0); break;
      case 'd': r.view = view_scroll(r.view, 0, r.view.height / 2); break;
      case 'u': r.view = view_scroll(r.view, 0, -r.view.height / 2); break;
      case 'g': r.view = view_goto_top(r.view); break;
      case 'G': r.view = view_goto_bottom(r.view); break;
      case '+': r.view = view_zoom_by(r.view, ZOOM_STEP); break;
      case '-': r.view = view_zoom_by(r.view, -ZOOM_STEP); break;
      case '=': r.view = view_zoom(r.view, PAGE_WIDTH); break;
      }
    }

    reader_render(&r);
  } while (win_wait(r.win));

quit:
  reader_destroy(&r);

  return 0;
}
