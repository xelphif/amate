/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include <stdlib.h>
#include <string.h>
#include <wayland-client.h>
#include <wld/pixman.h>
#include <wld/wayland.h>
#include <wld/wld.h>

#include "xdg-decoration-unstable-v1.h"
#include "xdg-shell.h"

#include "util.h"
#include "win.h"

/* Size of the window when the compositor leaves the choice to us. */
#define DEFAULT_WIDTH  800
#define DEFAULT_HEIGHT 600

#define BACKGROUND 0xFF000000

struct win {
  /* connection, and the globals we bind from it */
  struct wl_display    *display;
  struct wl_compositor *compositor;
  struct xdg_wm_base   *wm_base;

  struct zxdg_decoration_manager_v1 *decoman;

  /* window: a surface, given the role of a toplevel by xdg-shell */
  struct wl_surface   *surface;
  struct xdg_surface  *xdg_surface;
  struct xdg_toplevel *toplevel;

  struct zxdg_toplevel_decoration_v1 *deco;

  /* drawing: wld manages the buffers that we attach to the surface */
  struct wld_context  *wld_ctx;
  struct wld_renderer *wld_renderer;
  struct wld_surface  *wld_surface;

  /* input: a seat is one person's set of devices */
  struct wl_seat     *seat;
  struct wl_keyboard *keyboard; // NULL while there is none

  int32_t width;
  int32_t height;

  bool resized; // the size changed, but we have yet to draw at it
  bool closed;
};

/*
 * input: the seat and its keyboard
 */

/* Sent at the start, and again when a device is plugged in or taken away. */
static void seat_handle_capabilities(void *data, struct wl_seat *seat,
                                     uint32_t capabilities) {
  struct win *w = data;

  bool present = capabilities & WL_SEAT_CAPABILITY_KEYBOARD;

  if (present && !w->keyboard) {
    w->keyboard = wl_seat_get_keyboard(seat);
    logmsg(LOG_INFO, "keyboard found");
  } else if (!present && w->keyboard) {
    wl_keyboard_release(w->keyboard);
    w->keyboard = NULL;
  }
}

static void seat_handle_name(void *data, struct wl_seat *seat,
                             const char *name) {
  (void)data, (void)seat, (void)name;
}

static const struct wl_seat_listener seat_listener = {
    .capabilities = seat_handle_capabilities,
    .name         = seat_handle_name,
};

/*
 * connection: finding the compositor and what it offers
 */

/* The compositor pings to check that we are still responding. */
static void xdg_wm_base_handle_ping(void *data, struct xdg_wm_base *xdg_wm_base,
                                    uint32_t serial) {
  (void)data;
  xdg_wm_base_pong(xdg_wm_base, serial);
}

static const struct xdg_wm_base_listener xdg_wm_base_listener = {
    .ping = xdg_wm_base_handle_ping,
};

/* Called once for every global the compositor offers. We bind the ones we need,
 * at the lowest version that has what we use. */
static void registry_handle_global(void *data, struct wl_registry *registry,
                                   uint32_t name, const char *interface,
                                   uint32_t version) {
  struct win *w = data;

  (void)version;

  if (strcmp(interface, wl_compositor_interface.name) == 0) {
    w->compositor =
        wl_registry_bind(registry, name, &wl_compositor_interface, 4);
  } else if (strcmp(interface, xdg_wm_base_interface.name) == 0) {
    w->wm_base = wl_registry_bind(registry, name, &xdg_wm_base_interface, 1);
    xdg_wm_base_add_listener(w->wm_base, &xdg_wm_base_listener, NULL);
  } else if (strcmp(interface, zxdg_decoration_manager_v1_interface.name) ==
             0) {
    w->decoman = wl_registry_bind(registry, name,
                                  &zxdg_decoration_manager_v1_interface, 1);
  } else if (strcmp(interface, wl_seat_interface.name) == 0) {
    w->seat = wl_registry_bind(registry, name, &wl_seat_interface, 4);
    wl_seat_add_listener(w->seat, &seat_listener, w);
  }
}

static void registry_handle_global_remove(void               *data,
                                          struct wl_registry *registry,
                                          uint32_t            name) {
  (void)data, (void)registry, (void)name;
}

static const struct wl_registry_listener registry_listener = {
    .global        = registry_handle_global,
    .global_remove = registry_handle_global_remove,
};

static void compositor_connect(struct win *w) {
  w->display = wl_display_connect(NULL);
  if (!w->display) die("failed to connect to display");

  struct wl_registry *registry = wl_display_get_registry(w->display);
  wl_registry_add_listener(registry, &registry_listener, w);
  wl_display_roundtrip(w->display); // the globals are announced in here
  wl_registry_destroy(registry);

  if (!w->compositor) die("compositor does not offer wl_compositor");
  if (!w->wm_base) die("compositor does not offer xdg_wm_base");

  if (!w->seat) logmsg(LOG_WARN, "compositor does not offer wl_seat");
  if (!w->decoman)
    logmsg(LOG_WARN, "compositor does not offer zxdg_decoration_manager_v1");
}

/*
 * drawing
 */

/* Set up wld. This does not depend on the size of the window. */
static void canvas_init(struct win *w) {
  w->wld_ctx = wld_wayland_create_context(w->display, WLD_SHM, WLD_NONE);
  if (!w->wld_ctx) die("could not create wld_context");

  w->wld_renderer = wld_create_renderer(w->wld_ctx);
  if (!w->wld_renderer) die("could not create wld_renderer");
}

/* Replace the wld surface with one that fits the window, which must have a size
 * by now. A wld surface cannot change its own size. */
static void canvas_resize(struct win *w) {
  if (w->wld_surface) wld_destroy_surface(w->wld_surface);

  w->wld_surface = wld_wayland_create_surface(
      w->wld_ctx, w->width, w->height, WLD_FORMAT_XRGB8888, 0, w->surface);
  if (!w->wld_surface) die("could not create wld_surface");
}

/*
 * window: the toplevel and its events
 */

/* Marks the end of a configure sequence, which we must acknowledge before we
 * draw at the new size. */
static void xdg_surface_handle_configure(void               *data,
                                         struct xdg_surface *xdg_surface,
                                         uint32_t            serial) {
  (void)data;
  xdg_surface_ack_configure(xdg_surface, serial);
}

static const struct xdg_surface_listener xdg_surface_listener = {
    .configure = xdg_surface_handle_configure,
};

/* The size the compositor would like us to be, or 0 if we may choose. It also
 * sends this when only the state changes, such as on losing focus. */
static void xdg_toplevel_handle_configure(void                *data,
                                          struct xdg_toplevel *toplevel,
                                          int32_t width, int32_t height,
                                          struct wl_array *states) {
  (void)toplevel, (void)states;

  struct win *w = data;

  width  = width > 0 ? width : DEFAULT_WIDTH;
  height = height > 0 ? height : DEFAULT_HEIGHT;

  if (w->width != width || w->height != height) {
    w->resized = true;
    w->width   = width;
    w->height  = height;
  }

  logmsg(LOG_INFO, "toplevel dimensions: %d:%d", w->width, w->height);
}

static void xdg_toplevel_handle_close(void                *data,
                                      struct xdg_toplevel *toplevel) {
  (void)toplevel;

  struct win *w = data;

  w->closed = true;

  logmsg(LOG_INFO, "toplevel close handle called");
}

static const struct xdg_toplevel_listener xdg_toplevel_listener = {
    .configure = xdg_toplevel_handle_configure,
    .close     = xdg_toplevel_handle_close,
};

static void toplevel_init(struct win *w) {
  w->surface = wl_compositor_create_surface(w->compositor);

  w->xdg_surface = xdg_wm_base_get_xdg_surface(w->wm_base, w->surface);
  xdg_surface_add_listener(w->xdg_surface, &xdg_surface_listener, w);

  w->toplevel = xdg_surface_get_toplevel(w->xdg_surface);
  xdg_toplevel_add_listener(w->toplevel, &xdg_toplevel_listener, w);
  xdg_toplevel_set_title(w->toplevel, "pdf viewer");
  xdg_toplevel_set_app_id(w->toplevel, "amate");

  /* Some compositors, river among them, only draw a border if we ask for it. */
  if (w->decoman) {
    w->deco = zxdg_decoration_manager_v1_get_toplevel_decoration(w->decoman,
                                                                 w->toplevel);
    zxdg_toplevel_decoration_v1_set_mode(
        w->deco, ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
  }

  /* Committing without a buffer asks for the first configure, and we may not
   * attach one until it arrives. We have a size once the roundtrip is done. */
  wl_surface_commit(w->surface);
  wl_display_roundtrip(w->display);
}

/*
 * interface
 */

struct win *win_init(void) {
  struct win *w = calloc(1, sizeof(struct win));
  if (!w) die("failed to allocate win struct");

  compositor_connect(w);
  canvas_init(w);
  toplevel_init(w);

  logmsg(LOG_INFO, "window set up");

  return w;
}

/* Each object is destroyed before the ones it depends on. */
void win_destroy(struct win *w) {
  if (w->keyboard) wl_keyboard_release(w->keyboard);
  if (w->seat) wl_seat_destroy(w->seat);

  if (w->wld_surface) wld_destroy_surface(w->wld_surface);
  wld_destroy_renderer(w->wld_renderer);
  wld_destroy_context(w->wld_ctx);

  if (w->deco) zxdg_toplevel_decoration_v1_destroy(w->deco);

  xdg_toplevel_destroy(w->toplevel);
  xdg_surface_destroy(w->xdg_surface);
  wl_surface_destroy(w->surface);

  if (w->decoman) zxdg_decoration_manager_v1_destroy(w->decoman);

  xdg_wm_base_destroy(w->wm_base);
  wl_compositor_destroy(w->compositor);
  wl_display_disconnect(w->display);

  free(w);
}

bool win_wait(struct win *w) {
  if (wl_display_dispatch(w->display) == -1) {
    logmsg(LOG_ERR, "lost connection to the compositor");
    return false;
  }

  return !w->closed;
}

void win_size(const struct win *w, int *width, int *height) {
  *width  = w->width;
  *height = w->height;
}

void win_begin(struct win *w) {
  if (w->resized) { // always true for the first frame
    canvas_resize(w);
    w->resized = false;
  }

  /* wld reuses its buffers, and the compositor only updates what we mark as
   * damaged. We redraw everything, so we mark everything. */
  pixman_region32_t damage;
  pixman_region32_init_rect(&damage, 0, 0, w->width, w->height);
  bool ready = wld_surface_damage(w->wld_surface, &damage);
  pixman_region32_fini(&damage);
  if (!ready) die("failed to damage wld_surface");

  if (!wld_set_target_surface(w->wld_renderer, w->wld_surface))
    die("failed to set target wld_surface");

  wld_fill_rectangle(w->wld_renderer, BACKGROUND, 0, 0, w->width, w->height);
}

void win_image(struct win *w, uint32_t *pixels, int width, int height, int x,
               int y) {
  /* Wraps the pixels without copying them. Only the pixman context is able to
   * do this. The last argument is the length of a row in bytes. */
  struct wld_buffer *image = wld_import_buffer(
      wld_pixman_context, WLD_OBJECT_DATA, (union wld_object){.ptr = pixels},
      width, height, WLD_FORMAT_XRGB8888, width * sizeof *pixels);
  if (!image) die("could not import image");

  /* The destination comes before the source, as in memcpy. Whatever falls
   * outside the window is cut off. */
  wld_copy_rectangle(w->wld_renderer, image, x, y, 0, 0, width, height);

  wld_buffer_unreference(image);
}

void win_end(struct win *w) {
  wld_flush(w->wld_renderer);

  /* Attaches the buffer, sends the damage, and commits the surface. */
  if (!wld_swap(w->wld_surface)) die("wld_swap failed");
}
