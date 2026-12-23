// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/dispatch/dispatcher.hpp>

#include "../../fixtures/deferred_fixture.hpp"

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/hardware/device.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/functional/arithmetic.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/power.hpp>

#include <vector>

using namespace rexlib;

using value_list = std::vector<float32_t>;

TEST_CASE_METHOD(
	deferred_fixture,
	"the eager dispatcher should run a read after the write before it",
	"[eager_dispatcher][deferred]"
)
{
	auto x = make_array({ 1, 2, 3 });
	fill(x, 5.0F, context);
	const auto y = add(x, x, context);

	CHECK( read(y) == value_list{ 10, 10, 10 } );
}

TEST_CASE_METHOD(
	deferred_fixture,
	"the eager dispatcher should run a write after the reads before it",
	"[eager_dispatcher][deferred]"
)
{
	auto x = make_array({ 1, 2, 3 });
	const auto y = copy(x, context);
	const auto z = add(x, x, context);
	fill(x, 5.0F, context);

	CHECK( read(x) == value_list{ 5, 5, 5 } );
	CHECK( read(y) == value_list{ 1, 2, 3 } );
	CHECK( read(z) == value_list{ 2, 4, 6 } );
}

TEST_CASE_METHOD(
	deferred_fixture,
	"the eager dispatcher should run a write after the write before it",
	"[eager_dispatcher][deferred]"
)
{
	auto source = make_array({ 1, 2, 3 });
	auto x = make_array({ 0, 0, 0 });
	copy(source, context, &x);
	fill(x, 5.0F, context);
	REQUIRE( read(x) == value_list{ 5, 5, 5 } );

	// Runs the copy now, unless the fill already did.
	get_host_data(array_ref(source));

	CHECK( read(x) == value_list{ 5, 5, 5 } );
}

TEST_CASE_METHOD(
	deferred_fixture,
	"the eager dispatcher should order the commands of two queues",
	"[eager_dispatcher][deferred]"
)
{
	const auto &device = context.get_device_context();
	const auto other = context.with_device_context(
		device.on_queue(
			device.get_device_session()->get_device()->create_command_queue()
		)
	);

	auto x = make_array({ 1, 2, 3 });
	fill(x, 5.0F, context);
	const auto y = add(x, x, other);
	fill(x, 7.0F, context);

	CHECK( read(x) == value_list{ 7, 7, 7 } );
	CHECK( read(y) == value_list{ 10, 10, 10 } );
}

TEST_CASE_METHOD(
	deferred_fixture,
	"the eager dispatcher should run on the CPU what another device has "
	"pending",
	"[eager_dispatcher][deferred]"
)
{
	const auto cpu = make_context("cpu");
	auto x = make_array({ 1, 2, 3 });
	fill(x, 5.0F, context);
	const auto y = add(x, x, cpu);

	CHECK_FALSE( is_pending(x) );
	CHECK( read(y) == value_list{ 10, 10, 10 } );
}

TEST_CASE_METHOD(
	deferred_fixture,
	"the eager dispatcher should write an output it allocates after the "
	"commands that still use its memory",
	"[eager_dispatcher][deferred]"
)
{
	const auto user = submit([] {});
	const auto busy =
		make_busy_context(memory_resource_affinity::device, user);
	const auto x = make_array({ 1, 2, 3 });
	const auto y = add(x, x, busy);
	REQUIRE_FALSE( user.is_complete() );

	CHECK( read(y) == value_list{ 2, 4, 6 } );
	CHECK( user.is_complete() );
}

TEST_CASE_METHOD(
	deferred_fixture,
	"the eager dispatcher should use scratch after the commands that still "
	"use its memory",
	"[eager_dispatcher][deferred]"
)
{
	const auto user = submit([] {});
	const auto busy =
		make_busy_context(memory_resource_affinity::host, user);
	const auto x = make_array({ 1, 1 });

	// The output comes from the memory of the device, which nothing uses.
	const auto y = softmax(x, busy);
	REQUIRE_FALSE( user.is_complete() );

	CHECK( read(y) == value_list{ 0.5F, 0.5F } );
	CHECK( user.is_complete() );
}
