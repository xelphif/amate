/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include <mupdf/fitz.h>
#include <stdlib.h>

#include "doc.h"
#include "util.h"

/*
 * MuPDF reports errors by jumping out of fz_try and into fz_catch. We may
 * return from fz_catch, but never from fz_try or fz_always. A local that is set
 * within fz_try and used after it must be marked with fz_var.
 */

#define UNITS_PER_POINT 64

struct doc {
  fz_context  *ctx;
  fz_document *document; // NULL if we failed to open it
  int          pages;
};

struct doc *doc_open(const char *path) {
  struct doc *d = calloc(1, sizeof(struct doc));
  if (!d) die("failed to allocate doc struct");

  d->ctx = fz_new_context(NULL, NULL, FZ_STORE_DEFAULT);
  if (!d->ctx) die("could not create fz_context");

  fz_var(d); // never changes in fz_try, but gcc warns that it might

  fz_try(d->ctx) {
    fz_register_document_handlers(d->ctx);
    d->document = fz_open_document(d->ctx, path);
    d->pages    = fz_count_pages(d->ctx, d->document);
  }
  fz_catch(d->ctx) {
    logmsg(LOG_ERR, "%s", fz_caught_message(d->ctx));
    doc_destroy(d);
    return NULL;
  }

  if (d->pages < 1) {
    logmsg(LOG_ERR, "%s has no pages", path);
    doc_destroy(d);
    return NULL;
  }

  return d;
}

/* This also cleans up after a failed open, when there is no document yet. MuPDF
 * does nothing when asked to drop NULL. */
void doc_destroy(struct doc *d) {
  if (!d) return;

  fz_drop_document(d->ctx, d->document);
  fz_drop_context(d->ctx);
  free(d);
}

int doc_pages(const struct doc *d) { return d->pages; }

/* Round to the nearest unit. A broken document may have a page with no size, so
 * we never return less than 1. */
static int64_t points_to_units(float points) {
  int64_t units = points * UNITS_PER_POINT + 0.5f;

  return units > 0 ? units : 1;
}

bool doc_size(struct doc *d, int number, int64_t *width, int64_t *height) {
  fz_page *page = NULL;
  fz_rect  bounds;

  fz_var(page);
  fz_var(bounds);

  fz_try(d->ctx) {
    page   = fz_load_page(d->ctx, d->document, number);
    bounds = fz_bound_page(d->ctx, page);
  }
  fz_always(d->ctx) { fz_drop_page(d->ctx, page); }
  fz_catch(d->ctx) {
    logmsg(LOG_ERR, "%s", fz_caught_message(d->ctx));
    return false;
  }

  if (width) *width = points_to_units(bounds.x1 - bounds.x0);
  if (height) *height = points_to_units(bounds.y1 - bounds.y0);

  return true;
}

bool doc_render(struct doc *d, int number, uint32_t *pixels, int width,
                int height) {
  fz_page   *page   = NULL;
  fz_pixmap *pixmap = NULL;
  fz_device *device = NULL;

  fz_var(page);
  fz_var(pixmap);
  fz_var(device);

  fz_try(d->ctx) {
    page           = fz_load_page(d->ctx, d->document, number);
    fz_rect bounds = fz_bound_page(d->ctx, page);

    /* A page may start anywhere, so we move its corner to 0, then stretch it to
     * the size we want. fz_concat applies the move first. */
    fz_matrix move  = fz_translate(-bounds.x0, -bounds.y0);
    fz_matrix scale = fz_scale(width / (bounds.x1 - bounds.x0),
                               height / (bounds.y1 - bounds.y0));

    /* Draw straight into the memory of the caller. Blue, green, red, then alpha
     * (the 1) is how 0xAARRGGBB is stored on a little-endian machine. */
    pixmap = fz_new_pixmap_with_bbox_and_data(
        d->ctx, fz_device_bgr(d->ctx), fz_make_irect(0, 0, width, height), NULL,
        1, (unsigned char *)pixels);
    fz_clear_pixmap_with_value(d->ctx, pixmap, 0xFF); // the paper is white

    device = fz_new_draw_device(d->ctx, fz_concat(move, scale), pixmap);
    fz_run_page(d->ctx, page, device, fz_identity, NULL);
    fz_close_device(d->ctx, device); // finishes any drawing still pending
  }
  fz_always(d->ctx) {
    fz_drop_device(d->ctx, device);
    fz_drop_pixmap(d->ctx, pixmap);
    fz_drop_page(d->ctx, page);
  }
  fz_catch(d->ctx) {
    logmsg(LOG_ERR, "%s", fz_caught_message(d->ctx));
    return false;
  }

  return true;
}
