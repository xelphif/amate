/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include <libguile.h>

#include "reader.h"
#include "script.h"

/*
 * scm_with_guile starts Guile if it has to, calls a function, and returns what
 * that returned, or NULL if there was an error. Guile only looks for values on
 * the stack during the call, so an SCM must never leave the function.
 */

/* Scheme calls our functions with nothing but its own arguments, so this is how
 * they find the reader. Only script_init may set it. */
static struct reader *reader;

static void *init(void *data) {
  (void)data;
  return NULL;
}

static void *load(void *data) {
  scm_c_primitive_load(data);

  return data; // anything but NULL, to say that we got to the end
}

void script_init(struct reader *r) {
  reader = r;

  scm_with_guile(init, NULL);
}

bool script_load(const char *path) {
  return scm_with_guile(load, (void *)path);
}
