/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#ifndef SCRIPT_H
#define SCRIPT_H

#include <stdint.h>

/*
 * script: runs Scheme, which decides what the program does.
 *   Everything specific to Guile stays within script.c. There is only one Guile
 *   in a program, so there is no struct to pass around.
 */

struct reader;

/* Lend the reader to Scheme. It must last for as long as the program does. */
void script_init(struct reader *r);

/* Run a file. Whatever it defines stays defined, including anything before an
 * error. Returns false after printing the error, if there is one. */
bool script_load(const char *path);

/* Run whatever a key is bound to, given as an xkb keysym. Does nothing if it is
 * not bound. */
void script_dispatch(uint32_t sym);

#endif
