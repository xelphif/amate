/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#ifndef DOC_H
#define DOC_H

#include <stdint.h>

/*
 * doc: an open document, made up of one or more pages.
 *   Everything specific to MuPDF stays within doc.c. Pages count from 0.
 */

struct doc;

/* Returns NULL if the document cannot be opened or has no pages. */
struct doc *doc_open(const char *path);

/* Does nothing to NULL. */
void doc_destroy(struct doc *d);

int doc_pages(const struct doc *d);

/* Store the size of a page, in units of 1/64 of a point. Both are at least 1.
 * Either may be NULL if it is not needed. Returns false, storing nothing, if
 * the page cannot be read. */
bool doc_size(struct doc *d, int number, int64_t *width, int64_t *height);

/* Draw a whole page into `pixels`, stretched to fill `width` by `height`. The
 * caller provides the memory, and keeps the proportions if it wants them. Each
 * pixel is 0xXXRRGGBB, with no padding between rows. Returns false if the page
 * cannot be drawn, which leaves the pixels in an unknown state. */
bool doc_render(struct doc *d, int number, uint32_t *pixels, int width,
                int height);

#endif
