# SPDX-License-Identifier: GPL-3.0-only

# Adds a device named "deferred", which is the CPU with queues that run a
# command when it is first waited for. The CPU's programs serve it.
add_library(
	deferred-plugin MODULE
	deferred_command.cpp
	deferred_command_queue.cpp
	deferred_device.cpp
	deferred_device_backend.cpp
	deferred_plugin.cpp
)
target_link_libraries(
	deferred-plugin
	PRIVATE
		rexlib::rexlib
)
rexlib_enable_warnings(deferred-plugin)
