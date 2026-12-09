// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/transfer.hpp>

#include "../../../functional/fixtures/cpu_execution_context_fixture.hpp"

#include <rexlib/functional/creation.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>

using namespace rexlib;

TEST_CASE_METHOD(
	cpu_execution_context_fixture,
	"transfer to device aliases the input on CPU because host and device "
	"resources coincide",
	"[array_transfer][cpu]"
)
{
	const auto descriptor = make_descriptor({ 2, 3 });

	auto source = full(
		descriptor,
		memory_resource_affinity::host,
		scalar_value(2.0f),
		context
	);

	const auto result = transfer(
		source,
		memory_resource_affinity::device,
		context
	);

	CHECK( result.get_descriptor() == descriptor );

	// On CPU the device resource aliases the host resource, so no copy is made:
	// the result shares the source storage.
	CHECK( result.get_storage() == source.get_storage() );

	const auto values = read_host<float>(result, 6);
	for (const auto value : values)
	{
		CHECK( value == 2.0f );
	}
}

TEST_CASE_METHOD(
	cpu_execution_context_fixture,
	"to_device and to_host alias the input on CPU",
	"[array_transfer][cpu]"
)
{
	const auto descriptor = make_descriptor({ 2, 3 });

	auto source = full(
		descriptor,
		memory_resource_affinity::host,
		scalar_value(1.5f),
		context
	);

	const auto on_device = to_device(source, context);
	CHECK( on_device.get_storage() == source.get_storage() );

	const auto on_host = to_host(source, context);
	CHECK( on_host.get_storage() == source.get_storage() );

	const auto values = read_host<float>(on_device, 6);
	for (const auto value : values)
	{
		CHECK( value == 1.5f );
	}
}
