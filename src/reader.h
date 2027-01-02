/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#ifndef READER_H
#define READER_H

#include "core/view.h"

/*
 * reader: a window, and the file that is open in it.
 *   It owns everything here. There is always a layout, which has no pages while
 *   no file is open, so that the view has something to look at.
 */

struct reader {
  struct win    *win;
  struct doc    *doc; // NULL while no file is open
  struct layout *layout;
  struct view    view;  // of `layout`, for the caller to change
  struct view    drawn; // what is on the screen, or zero to draw it again
};

/* A new window with no file open in it. */
struct reader reader_init(void);
void          reader_destroy(struct reader *r);

/* Open a file in place of the current one, with pages `zoom` pixels wide.
 * Returns false if it cannot be read, which leaves the reader as it was. */
bool reader_open(struct reader *r, const char *path, int zoom);

/* Draw every page that is at least partly within the window, or only the
 * background if no file is open. Does nothing if the view is already drawn, so
 * call it once after any number of changes. */
void reader_render(struct reader *r);

#endif
