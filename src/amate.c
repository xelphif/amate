/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include "win.h"

int main() {
  struct win *w = win_init();

  while (win_wait(w)) {
  }

  win_destroy(w);

  return 0;
}
