// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/core/hardware/device_type.hpp>

#include <string>
#include <tuple>

using namespace rexlib;

TEST_CASE(
	"to_string of a device_type should produce the expected string",
	"[device_type]"
)
{
	device_type type;
	std::string expected;
	std::tie(type, expected) = GENERATE(
		table<device_type, std::string>({
			{ device_type::unknown, "unknown" },
			{ device_type::cpu, "CPU" },
			{ device_type::gpu, "GPU" },
			{ device_type::integrated_gpu, "iGPU" }
		})
	);

	CHECK( std::string(to_string(type)) == expected );
}

TEST_CASE(
	"to_string of an out of range device_type should produce an empty "
	"string",
	"[device_type]"
)
{
	const auto type = static_cast<device_type>(1234);

	CHECK( std::string(to_string(type)).empty() );
}
