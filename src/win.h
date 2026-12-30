/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#ifndef WIN_H
#define WIN_H

#include <stdint.h>

/*
 * win: a single window on a Wayland compositor.
 *   Everything specific to Wayland and wld stays within win.c.
 */

struct win;

/* Connect to the compositor and open a window. Dies if either fails. */
struct win *win_init(void);

/* Close the window, disconnect, and free `w`. */
void win_destroy(struct win *w);

/* Show an image in the top left corner of the window, in place of the last one.
 * Each pixel is 0xXXRRGGBB, with no padding between rows. We do not copy them,
 * so they must last until the next image or the end of the window. */
void win_show(struct win *w, uint32_t *pixels, int width, int height);

/* Sleep until the compositor sends events, then handle them. Returns false once
 * the window is closed or the connection is lost. */
bool win_wait(struct win *w);

/* The size of the window in pixels. */
void win_size(const struct win *w, int *width, int *height);

#endif
