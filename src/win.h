/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#ifndef WIN_H
#define WIN_H

#include <stddef.h>
#include <stdint.h>

/*
 * win: a single window on a Wayland compositor.
 *   Everything specific to Wayland, wld and xkb stays within win.c.
 */

struct win;

/* Connect to the compositor and open a window. Dies if either fails. */
struct win *win_init(void);

/* Close the window, disconnect, and free `w`. */
void win_destroy(struct win *w);

/* Sleep until the compositor sends events, then handle them. Returns false once
 * the window is closed or the connection is lost. */
bool win_wait(struct win *w);

/* The size of the window in pixels. */
void win_size(const struct win *w, int *width, int *height);

/* Start a frame, filled with the background. */
void win_begin(struct win *w);

/* Copy an image into the frame with its top left corner at `x`, `y`, which may
 * lie outside the window. The pixels are only read during the call. */
void win_image(struct win *w, uint32_t *pixels, int width, int height, int x,
               int y);

/* Show the frame. */
void win_end(struct win *w);

/* Take the oldest key press that has not been read yet, as an xkb keysym.
 * Returns false if there are none. */
bool win_key(struct win *w, uint32_t *sym);

/* Write the name of a key: the character it types, such as "j" or "+", or what
 * xkb calls it if that is not visible, such as "Return" or "Down". Longer names
 * are cut off at `size`. */
void win_keyname(uint32_t sym, char *name, size_t size);

#endif
