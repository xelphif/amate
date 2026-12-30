/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include "util.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define RED    "\033[1;31m"
#define YELLOW "\033[1;33m"
#define CYAN   "\033[1;36m"
#define RESET  "\033[0m"

void _die(const char *filename, int ln, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);

  fprintf(stderr, "%s:%d: ", filename, ln);
  vfprintf(stderr, fmt, args);
  fputc('\n', stderr);

  va_end(args);
  abort();
}

/* Whether to color a stream. It must be a terminal that is able to, and a
 * NO_COLOR that holds anything (no-color.org) must not forbid it. */
static bool colored(FILE *stream) {
  const char *no = getenv("NO_COLOR"), *term = getenv("TERM");

  if (no && *no) return false;

  return term && strcmp(term, "dumb") && isatty(fileno(stream));
}

void _logmsg(enum log_level level, const char *filename, int ln,
             const char *fmt, ...) {
  const struct {
    const char *label, *code;
  } l[] = {
      [LOG_INFO] = {"INFO", CYAN  },
      [LOG_WARN] = {"WARN", YELLOW},
      [LOG_ERR]  = {"ERR",  RED   },
  };

  bool color = colored(stderr);

  va_list args;
  va_start(args, fmt);

  fprintf(stderr, "%s%s%s :: %s:%d: ", color ? l[level].code : "",
          l[level].label, color ? RESET : "", filename, ln);
  vfprintf(stderr, fmt, args);
  fputc('\n', stderr);

  va_end(args);
}
