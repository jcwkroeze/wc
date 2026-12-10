// wsctl: list, create, activate and remove workspaces by name over the
// ext-workspace-v1 Wayland protocol.
//
//   wsctl list            one name per line, active space marked with '*'
//   wsctl create NAME [DIR]
//                         DIR (absolute) becomes the space's working
//                         directory, via labwc's labwc-space-v1 protocol
//   wsctl activate NAME
//   wsctl remove NAME
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wayland-client.h>
#include "ext-workspace-v1-client-protocol.h"
#include "labwc-space-v1-client-protocol.h"

#define MAX_WORKSPACES 256

struct ws {
	struct ext_workspace_handle_v1 *handle;
	char *name;
	uint32_t state;
	int removed;
};

static struct ext_workspace_manager_v1 *manager;
static struct labwc_space_manager_v1 *space_manager;
static struct ext_workspace_group_handle_v1 *group;
static struct ws workspaces[MAX_WORKSPACES];
static int n_workspaces;

static void
ws_id(void *data, struct ext_workspace_handle_v1 *h, const char *id)
{
}

static void
ws_name(void *data, struct ext_workspace_handle_v1 *h, const char *name)
{
	struct ws *ws = data;
	free(ws->name);
	ws->name = strdup(name);
}

static void
ws_coordinates(void *data, struct ext_workspace_handle_v1 *h,
		struct wl_array *coordinates)
{
}

static void
ws_state(void *data, struct ext_workspace_handle_v1 *h, uint32_t state)
{
	struct ws *ws = data;
	ws->state = state;
}

static void
ws_capabilities(void *data, struct ext_workspace_handle_v1 *h, uint32_t caps)
{
}

static void
ws_removed(void *data, struct ext_workspace_handle_v1 *h)
{
	struct ws *ws = data;
	ws->removed = 1;
}

static const struct ext_workspace_handle_v1_listener ws_listener = {
	.id = ws_id,
	.name = ws_name,
	.coordinates = ws_coordinates,
	.state = ws_state,
	.capabilities = ws_capabilities,
	.removed = ws_removed,
};

static void
manager_workspace_group(void *data, struct ext_workspace_manager_v1 *m,
		struct ext_workspace_group_handle_v1 *g)
{
	/* labwc has a single group; keep the first one */
	if (!group) {
		group = g;
	}
}

static void
manager_workspace(void *data, struct ext_workspace_manager_v1 *m,
		struct ext_workspace_handle_v1 *h)
{
	if (n_workspaces == MAX_WORKSPACES) {
		return;
	}
	struct ws *ws = &workspaces[n_workspaces++];
	ws->handle = h;
	ext_workspace_handle_v1_add_listener(h, &ws_listener, ws);
}

static void
manager_done(void *data, struct ext_workspace_manager_v1 *m)
{
}

static void
manager_finished(void *data, struct ext_workspace_manager_v1 *m)
{
}

static const struct ext_workspace_manager_v1_listener manager_listener = {
	.workspace_group = manager_workspace_group,
	.workspace = manager_workspace,
	.done = manager_done,
	.finished = manager_finished,
};

static void
registry_global(void *data, struct wl_registry *registry, uint32_t name,
		const char *interface, uint32_t version)
{
	if (!strcmp(interface, ext_workspace_manager_v1_interface.name)) {
		manager = wl_registry_bind(registry, name,
			&ext_workspace_manager_v1_interface, 1);
		ext_workspace_manager_v1_add_listener(manager,
			&manager_listener, NULL);
	} else if (!strcmp(interface, labwc_space_manager_v1_interface.name)) {
		space_manager = wl_registry_bind(registry, name,
			&labwc_space_manager_v1_interface, 1);
	}
}

static void
registry_global_remove(void *data, struct wl_registry *registry, uint32_t name)
{
}

static const struct wl_registry_listener registry_listener = {
	.global = registry_global,
	.global_remove = registry_global_remove,
};

static struct ws *
find(const char *name)
{
	for (int i = 0; i < n_workspaces; i++) {
		struct ws *ws = &workspaces[i];
		if (!ws->removed && ws->name && !strcmp(ws->name, name)) {
			return ws;
		}
	}
	return NULL;
}

static int
usage(void)
{
	fprintf(stderr, "usage: wsctl list | create NAME [DIR] | activate NAME | remove NAME\n");
	return 2;
}

int
main(int argc, char **argv)
{
	if (argc < 2) {
		return usage();
	}
	const char *cmd = argv[1];
	const char *arg = argc > 2 ? argv[2] : NULL;

	struct wl_display *display = wl_display_connect(NULL);
	if (!display) {
		fprintf(stderr, "wsctl: cannot connect to Wayland display\n");
		return 1;
	}
	struct wl_registry *registry = wl_display_get_registry(display);
	wl_registry_add_listener(registry, &registry_listener, NULL);

	/* First roundtrip binds the manager, second receives its state */
	wl_display_roundtrip(display);
	wl_display_roundtrip(display);

	if (!manager) {
		const char *socket = getenv("WAYLAND_DISPLAY");
		fprintf(stderr, "wsctl: compositor on WAYLAND_DISPLAY=%s does not "
			"support ext-workspace-v1 (is this terminal inside labwc?)\n",
			socket ? socket : "(unset)");
		return 1;
	}

	if (!strcmp(cmd, "list")) {
		for (int i = 0; i < n_workspaces; i++) {
			struct ws *ws = &workspaces[i];
			if (ws->removed || !ws->name) {
				continue;
			}
			int active = ws->state & EXT_WORKSPACE_HANDLE_V1_STATE_ACTIVE;
			printf("%s%s\n", active ? "* " : "  ", ws->name);
		}
		return 0;
	}

	if (!arg) {
		return usage();
	}

	const char *dir = argc > 3 ? argv[3] : NULL;

	if (!strcmp(cmd, "create")) {
		if (!group) {
			fprintf(stderr, "wsctl: no workspace group\n");
			return 1;
		}
		if (dir && dir[0] != '/') {
			fprintf(stderr, "wsctl: directory must be absolute: %s\n", dir);
			return 1;
		}
		if (dir && !space_manager) {
			fprintf(stderr, "wsctl: compositor does not support "
				"labwc-space-v1 (is labwc rebuilt?)\n");
			return 1;
		}
		ext_workspace_group_handle_v1_create_workspace(group, arg);
	} else if (!strcmp(cmd, "activate") || !strcmp(cmd, "remove")) {
		struct ws *ws = find(arg);
		if (!ws) {
			fprintf(stderr, "wsctl: no workspace named '%s'\n", arg);
			return 1;
		}
		if (!strcmp(cmd, "activate")) {
			ext_workspace_handle_v1_activate(ws->handle);
		} else {
			ext_workspace_handle_v1_remove(ws->handle);
		}
	} else {
		return usage();
	}

	ext_workspace_manager_v1_commit(manager);
	wl_display_roundtrip(display);

	/* After the roundtrip labwc has created the space, so it has a name */
	if (!strcmp(cmd, "create") && dir) {
		labwc_space_manager_v1_set_directory(space_manager, arg, dir);
		wl_display_roundtrip(display);
	}
	wl_display_disconnect(display);
	return 0;
}
