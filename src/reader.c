/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include <stdlib.h>

#include "core/layout.h"
#include "doc.h"
#include "reader.h"
#include "util.h"
#include "win.h"

struct reader reader_init(void) {
  struct layout *l = layout_init();

  /* Scheme may change the view before the window gives it a size, so it has to
   * be within its limits from the start. */
  struct reader r = {
      .win    = win_init(),
      .layout = l,
      .view   = view_resize((struct view){.layout = l}, 0, 0),
  };

  return r;
}

void reader_destroy(struct reader *r) {
  win_destroy(r->win);
  doc_destroy(r->doc);
  layout_destroy(r->layout);
}

bool reader_open(struct reader *r, const char *path, int zoom) {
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

  /* Start at the top of the new file, in a window of the same size. */
  struct view v = {.layout = l, .zoom = zoom};

  r->doc    = d;
  r->layout = l;
  r->view   = view_resize(v, r->view.width, r->view.height);
  r->drawn  = (struct view){0};

  return true;

cleanup:
  doc_destroy(d);
  layout_destroy(l);
  return false;
}

void reader_render(struct reader *r) {
  if (view_equal(r->view, r->drawn)) return;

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

  r->drawn = r->view;
}
