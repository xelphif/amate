/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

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

/*
 * reader: a window, and the file that is open in it.
 *   It owns everything here. There is always a layout, which has no pages while
 *   no file is open, so that the view has something to look at.
 */

struct reader {
  struct win    *win;
  struct doc    *doc; // NULL while no file is open
  struct layout *layout;
  struct view    view; // of `layout`
};

static struct reader reader_init(void) {
  struct layout *l = layout_init();
  struct reader  r = {
      .win    = win_init(),
      .layout = l,
      .view   = {.layout = l, .zoom = PAGE_WIDTH},
  };

  return r;
}

static void reader_destroy(struct reader *r) {
  win_destroy(r->win);
  doc_destroy(r->doc);
  layout_destroy(r->layout);
}

/* Open a file in place of the current one. Returns false if it cannot be read,
 * which leaves the reader as it was. */
static bool reader_open(struct reader *r, const char *path) {
  struct doc *d = doc_open(path);
  if (!d) return false;

  int pages = doc_pages(d);

  struct layout *l = layout_init();

  /* The column is as wide as the first page. Any other page is stretched to the
   * same width, so its height is stretched to match. */
  if (!doc_size(d, 0, &l->width, NULL)) goto cleanup;
  for (int i = 0; i < pages; i++) {
    int64_t w, h;
    if (!doc_size(d, i, &w, &h)) goto cleanup;
    layout_append(l, h * l->width / w);
  }

  /* Nothing can fail from here on, so we may let go of the current file. */
  doc_destroy(r->doc);
  layout_destroy(r->layout);

  /* The view starts at the top with no size. No window is 0 by 0, so the next
   * resize makes a difference and we draw. */
  r->doc    = d;
  r->layout = l;
  r->view   = (struct view){.layout = l, .zoom = PAGE_WIDTH};

  return true;

cleanup:
  doc_destroy(d);
  layout_destroy(l);
  return false;
}

/* Draw every page that is at least partly within the window, or only the
 * background if no file is open. */
static void reader_render(struct reader *r) {
  win_begin(r->win);

  if (r->doc) {
    for (int i = view_pageat(r->view); i < doc_pages(r->doc); i++) {
      struct rect rect = view_rect(r->view, i);
      if (rect.y >= r->view.height) break; // the rest are below the window

      uint32_t *buf = malloc(sizeof *buf * rect.width * rect.height);
      if (!buf) die("could not allocate image buffer");

      /* A page that cannot be drawn is left as background. */
      if (doc_render(r->doc, i, buf, rect.width, rect.height))
        win_image(r->win, buf, rect.width, rect.height, rect.x, rect.y);

      free(buf);
    }
  }

  win_end(r->win);
}

int main(int argc, char *argv[]) {
  struct reader r = reader_init();

  if (argc == 2 && !reader_open(&r, argv[1])) {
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
