/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include <libguile.h>

#include "core/view.h"
#include "reader.h"
#include "script.h"
#include "win.h"

/*
 * scm_with_guile starts Guile if it has to, calls a function, and returns what
 * that returned, or NULL if there was an error. Guile only looks for values on
 * the stack during the call, so an SCM must never leave the function.
 */

/* Scheme calls our functions with nothing but its own arguments, so this is how
 * they find the reader. Only script_init may set it. */
static struct reader *reader;

/*
 * What Scheme may call. Each does one thing, and leaves it to Scheme to decide
 * how much and when.
 */

static SCM scroll(SCM dx, SCM dy) {
  reader->view = view_scroll(reader->view, scm_to_int(dx), scm_to_int(dy));

  return SCM_UNSPECIFIED;
}

static SCM goto_top(void) {
  reader->view = view_goto_top(reader->view);

  return SCM_UNSPECIFIED;
}

static SCM goto_bottom(void) {
  reader->view = view_goto_bottom(reader->view);

  return SCM_UNSPECIFIED;
}

static SCM zoom_by(SCM step) {
  reader->view = view_zoom_by(reader->view, scm_to_int(step));

  return SCM_UNSPECIFIED;
}

static SCM zoom(SCM n) {
  reader->view = view_zoom(reader->view, scm_to_int(n));

  return SCM_UNSPECIFIED;
}

static SCM window_height(void) { return scm_from_int(reader->view.height); }

static void *init(void *data) {
  (void)data;

  /* The name, then how many arguments are required, optional, and extra. */
  scm_c_define_gsubr("scroll", 2, 0, 0, scroll);
  scm_c_define_gsubr("goto-top", 0, 0, 0, goto_top);
  scm_c_define_gsubr("goto-bottom", 0, 0, 0, goto_bottom);
  scm_c_define_gsubr("zoom-by", 1, 0, 0, zoom_by);
  scm_c_define_gsubr("zoom", 1, 0, 0, zoom);
  scm_c_define_gsubr("window-height", 0, 0, 0, window_height);

  return NULL;
}

static void *load(void *data) {
  scm_c_primitive_load(data);

  return data; // anything but NULL, to say that we got to the end
}

/* We look the procedure up each time, so that it may be redefined while the
 * program runs. No modifiers yet, as win does not report them. */
static void *dispatch(void *name) {
  SCM dispatch_key = scm_variable_ref(scm_c_lookup("dispatch-key"));

  scm_call_2(dispatch_key, SCM_EOL, scm_from_utf8_string(name));

  return name;
}

void script_init(struct reader *r) {
  reader = r;

  scm_with_guile(init, NULL);
}

bool script_load(const char *path) {
  return scm_with_guile(load, (void *)path);
}

void script_dispatch(uint32_t sym) {
  char name[64];
  win_keyname(sym, name, sizeof name);

  scm_with_guile(dispatch, name);
}
