project('space', 'c', default_options: ['warning_level=2'])

wayland_client = dependency('wayland-client')
wayland_protocols = dependency('wayland-protocols', version: '>=1.40')
wayland_scanner = find_program(
	dependency('wayland-scanner', native: true).get_variable('wayland_scanner'))

proto_xml = wayland_protocols.get_variable('pkgdatadir') \
	/ 'staging/ext-workspace/ext-workspace-v1.xml'

proto_h = custom_target('ext-workspace-v1-client-protocol.h',
	input: proto_xml,
	output: 'ext-workspace-v1-client-protocol.h',
	command: [wayland_scanner, 'client-header', '@INPUT@', '@OUTPUT@'])

proto_c = custom_target('ext-workspace-v1-protocol.c',
	input: proto_xml,
	output: 'ext-workspace-v1-protocol.c',
	command: [wayland_scanner, 'private-code', '@INPUT@', '@OUTPUT@'])

# labwc's own protocol, from the labwc fork next to this folder
space_xml = files('../labwc/protocols/labwc-space-v1.xml')

space_h = custom_target('labwc-space-v1-client-protocol.h',
	input: space_xml,
	output: 'labwc-space-v1-client-protocol.h',
	command: [wayland_scanner, 'client-header', '@INPUT@', '@OUTPUT@'])

space_c = custom_target('labwc-space-v1-protocol.c',
	input: space_xml,
	output: 'labwc-space-v1-protocol.c',
	command: [wayland_scanner, 'private-code', '@INPUT@', '@OUTPUT@'])

executable('wsctl', 'wsctl.c', proto_h, proto_c, space_h, space_c,
	dependencies: wayland_client,
	c_args: ['-Wno-unused-parameter'])
