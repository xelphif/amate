/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#ifndef UTIL_H
#define UTIL_H

/* Print a formatted message with its source location to stderr, then abort. */
#define die(fmt, ...) _die(__FILE__, __LINE__, fmt __VA_OPT__(, ) __VA_ARGS__)

[[gnu::format(printf, 3, 4)]] [[noreturn]]
void _die(const char *filename, int ln, const char *fmt, ...);

enum log_level { LOG_INFO, LOG_WARN, LOG_ERR };

/* Print a formatted message with its level and source location to stderr. */
#define logmsg(level, fmt, ...) \
  _logmsg((level), __FILE__, __LINE__, fmt __VA_OPT__(, ) __VA_ARGS__)

[[gnu::format(printf, 4, 5)]]
void _logmsg(enum log_level level, const char *filename, int ln,
             const char *fmt, ...);

#endif
