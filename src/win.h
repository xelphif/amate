/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#ifndef WIN_H
#define WIN_H

/*
 * win: a single window on a Wayland compositor.
 *   Everything specific to Wayland and wld stays within win.c.
 */

struct win;

/* Connect to the compositor and open a window. Dies if either fails. */
struct win *win_init(void);

/* Close the window, disconnect, and free `w`. */
void win_destroy(struct win *w);

/* Sleep until the compositor sends events, then handle them. Returns false once
 * the window is closed or the connection is lost. */
bool win_wait(struct win *w);

#endif
