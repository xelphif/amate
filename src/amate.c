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

int main(int argc, char *argv[]) {
  setlocale(LC_ALL, ""); // or Guile prints anything beyond ASCII as `?`

  struct reader r = reader_init();

  /* If this fails, the error is printed and we carry on without it. */
  script_init(&r);
  script_load(SCHEME_DIR "/amate.scm");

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
      if (sym == 'q') goto quit; // not in Scheme, so there is always a way out
      script_dispatch(sym);
    }

    reader_render(&r);
  } while (win_wait(r.win));

quit:
  reader_destroy(&r);

  return 0;
}
