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
  else if (strcmp(interface, xdg_wm_base_interface.name) == 0)
    w->wm_base = wl_registry_bind(registry, name, &xdg_wm_base_interface, 1);
}

static void registry_handle_global_remove(void               *data,
                                          struct wl_registry *registry,
                                          uint32_t            name) {
  (void)data;
  (void)registry;
  (void)name;
}

static const struct wl_registry_listener registry_listener = {
    .global        = registry_handle_global,
    .global_remove = registry_handle_global_remove,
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

  logmsg(LOG_INFO, "Connection established!");

  return w;
}

void win_destroy(struct win *w) {
  wl_compositor_destroy(w->compositor);
  wl_shm_destroy(w->shm);
  xdg_wm_base_destroy(w->wm_base);
  wl_display_disconnect(w->display);
  free(w);
}
