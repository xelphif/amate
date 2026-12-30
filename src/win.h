/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#ifndef WIN_H
#define WIN_H

struct win;

struct win *win_init(void);
void        win_destroy(struct win *w);

#endif
