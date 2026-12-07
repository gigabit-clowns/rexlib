// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/cpu_plugin.hpp>

#include <rexlib/core/hardware/device_service.hpp>
#include <rexlib/core/library_version.hpp>
#include <rexlib/core/service_catalog.hpp>

#include <string>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

TEST_CASE(
	"cpu_plugin is named rexlib-cpu",
	"[cpu_plugin]"
)
{
	CHECK( cpu_plugin().get_name() == "rexlib-cpu" );
}

TEST_CASE(
	"cpu_plugin has the version of the library",
	"[cpu_plugin]"
)
{
	CHECK( cpu_plugin().get_version() == get_library_version() );
}

TEST_CASE(
	"cpu_plugin registers the CPU device backend at a catalog",
	"[cpu_plugin]"
)
{
	service_catalog catalog(false);
	std::vector<std::string> backends;

	cpu_plugin().register_at(catalog);
	catalog.get_service<device_service>()->enumerate_backends(backends);

	CHECK( backends == std::vector<std::string>{ "cpu" } );
}
