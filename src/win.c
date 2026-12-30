/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Copyright (C) 2026 Joshua Quiroz
 * Licensed under GNU Affero GPL v3 or later; see LICENSE.
 */

#include <stdlib.h>
#include <string.h>
#include <wayland-client.h>

#include "xdg-shell.h"

#include "util.h"
#include "win.h"

struct win {
  struct wl_display    *display;
  struct wl_compositor *compositor;
  struct wl_shm        *shm;
  struct xdg_wm_base   *wm_base;

  struct wl_surface   *surface;
  struct xdg_surface  *xdg_surface;
  struct xdg_toplevel *toplevel;
};

static void xdg_wm_base_handle_ping(void *data, struct xdg_wm_base *xdg_wm_base,
                                    uint32_t serial) {
  (void)data;
  xdg_wm_base_pong(xdg_wm_base, serial);
}

static const struct xdg_wm_base_listener xdg_wm_base_listener = {
    .ping = xdg_wm_base_handle_ping,
};

static void registry_handle_global(void *data, struct wl_registry *registry,
                                   uint32_t name, const char *interface,
                                   uint32_t version) {
  struct win *w = data;

  (void)version;

  if (strcmp(interface, wl_compositor_interface.name) == 0)
    w->compositor =
        wl_registry_bind(registry, name, &wl_compositor_interface, 4);
  else if (strcmp(interface, wl_shm_interface.name) == 0)
    w->shm = wl_registry_bind(registry, name, &wl_shm_interface, 1);
  else if (strcmp(interface, xdg_wm_base_interface.name) == 0) {
    w->wm_base = wl_registry_bind(registry, name, &xdg_wm_base_interface, 1);
    xdg_wm_base_add_listener(w->wm_base, &xdg_wm_base_listener, NULL);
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

static void xdg_surface_handle_configure(void               *data,
                                         struct xdg_surface *xdg_surface,
                                         uint32_t            serial) {
  (void)data;
  xdg_surface_ack_configure(xdg_surface, serial);
}

static const struct xdg_surface_listener xdg_surface_listener = {
    .configure = xdg_surface_handle_configure,
};

static void xdg_toplevel_handle_configure(void                *data,
                                          struct xdg_toplevel *toplevel,
                                          int32_t width, int32_t height,
                                          struct wl_array *states) {

  (void)data, (void)toplevel, (void)states;

  logmsg(LOG_INFO, "toplevel dimensions: %d:%d", width, height);
}

static void xdg_toplevel_handle_close(void                *data,
                                      struct xdg_toplevel *xdg_toplevel) {

  (void)data, (void)xdg_toplevel;

  logmsg(LOG_INFO, "toplevel close handle called");
}

static const struct xdg_toplevel_listener xdg_toplevel_listener = {
    .configure = xdg_toplevel_handle_configure,
    .close     = xdg_toplevel_handle_close,
};

struct win *win_init(void) {
  struct win *w = calloc(1, sizeof(struct win));
  if (!w) die("failed to allocate win struct");

  w->display = wl_display_connect(NULL);
  if (!w->display) die("failed to connect to display");

  struct wl_registry *registry = wl_display_get_registry(w->display);
  wl_registry_add_listener(registry, &registry_listener, w);
  wl_display_roundtrip(w->display);

  wl_registry_destroy(registry);

  if (!w->compositor) die("compositor does not offer wl_compositor");
  if (!w->shm) die("compositor does not offer wl_shm");
  if (!w->wm_base) die("compositor does not offer xdg_wm_base");

  w->surface = wl_compositor_create_surface(w->compositor);

  w->xdg_surface = xdg_wm_base_get_xdg_surface(w->wm_base, w->surface);
  xdg_surface_add_listener(w->xdg_surface, &xdg_surface_listener, NULL);

  w->toplevel = xdg_surface_get_toplevel(w->xdg_surface);
  xdg_toplevel_add_listener(w->toplevel, &xdg_toplevel_listener, NULL);
  xdg_toplevel_set_title(w->toplevel, "amate");
  xdg_toplevel_set_app_id(w->toplevel, "amate");

  wl_surface_commit(w->surface);

  wl_display_roundtrip(w->display);

  logmsg(LOG_INFO, "Connection established!");

  return w;
}

void win_destroy(struct win *w) {
  xdg_toplevel_destroy(w->toplevel);
  xdg_surface_destroy(w->xdg_surface);
  wl_surface_destroy(w->surface);

  wl_compositor_destroy(w->compositor);
  wl_shm_destroy(w->shm);
  xdg_wm_base_destroy(w->wm_base);

  wl_display_disconnect(w->display);
  free(w);
}
