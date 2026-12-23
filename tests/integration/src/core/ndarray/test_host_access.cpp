// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/ndarray/host_access.hpp>

#include "../../fixtures/deferred_fixture.hpp"

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/functional/arithmetic.hpp>
#include <rexlib/functional/creation.hpp>

#include <atomic>
#include <stdexcept>
#include <thread>
#include <vector>

using namespace rexlib;

using value_list = std::vector<float32_t>;

TEST_CASE_METHOD(
	deferred_fixture,
	"get_host_data should run the pending write of an array to read it",
	"[host_access][deferred]"
)
{
	auto x = make_array({ 1, 2, 3 });
	fill(x, 5.0F, context);
	REQUIRE( is_pending(x) );

	const auto *data =
		static_cast<const float32_t*>(get_host_data(const_array_ref(x)));

	CHECK_FALSE( is_pending(x) );
	CHECK( value_list(data, data + 3) == value_list{ 5, 5, 5 } );
}

TEST_CASE_METHOD(
	deferred_fixture,
	"get_host_data should leave the pending reads of an array to read it",
	"[host_access][deferred]"
)
{
	const auto x = make_array({ 1, 2, 3 });
	const auto y = copy(x, context);

	get_host_data(const_array_ref(x));

	CHECK( is_pending(y) );
	CHECK( read(y) == value_list{ 1, 2, 3 } );
}

TEST_CASE_METHOD(
	deferred_fixture,
	"get_host_data should run the pending reads of an array to write it",
	"[host_access][deferred]"
)
{
	auto x = make_array({ 1, 2, 3 });
	const auto y = copy(x, context);
	const auto z = add(x, x, context);
	REQUIRE( is_pending(y) );
	REQUIRE( is_pending(z) );

	auto *data = static_cast<float32_t*>(get_host_data(array_ref(x)));
	CHECK_FALSE( is_pending(y) );
	CHECK_FALSE( is_pending(z) );
	data[0] = 100;

	CHECK( read(y) == value_list{ 1, 2, 3 } );
	CHECK( read(z) == value_list{ 2, 4, 6 } );
}

TEST_CASE(
	"get_host_data should read a pending array after its device and its "
	"inputs are gone",
	"[host_access][deferred]"
)
{
	array result;
	{
		const deferred_fixture device;
		const auto x = device.make_array({ 1, 2, 3 });
		const auto doubled = add(x, x, device.context);
		result = add(doubled, x, device.context);
	}
	REQUIRE( deferred_fixture::is_pending(result) );

	const auto *data =
		static_cast<const float32_t*>(get_host_data(const_array_ref(result)));

	CHECK( value_list(data, data + 3) == value_list{ 3, 6, 9 } );
}

TEST_CASE_METHOD(
	deferred_fixture,
	"get_host_data should throw what the pending write threw every time",
	"[host_access][deferred]"
)
{
	std::atomic<int> runs{0};
	const auto x = make_array({ 1, 2, 3 });
	x.get_access_hazard_tracker()->add(
		submit([&runs]
		{
			++runs;
			throw std::runtime_error("The command failed.");
		}),
		write_only
	);
	const auto y = add(x, x, context);

	CHECK_THROWS_AS( get_host_data(const_array_ref(x)), std::runtime_error );
	CHECK_THROWS_AS( get_host_data(const_array_ref(x)), std::runtime_error );
	CHECK_THROWS_AS( get_host_data(const_array_ref(y)), std::runtime_error );
	CHECK( runs == 1 );
}

TEST_CASE_METHOD(
	deferred_fixture,
	"get_host_data should run a command two threads wait for once",
	"[host_access][deferred]"
)
{
	std::atomic<int> runs{0};
	const auto x = make_array({ 1, 2, 3 });
	x.get_access_hazard_tracker()->add(
		submit([&runs] { ++runs; }),
		write_only
	);
	const auto y = add(x, x, context);
	const auto z = multiply(x, x, context);

	std::thread other([&y] { get_host_data(const_array_ref(y)); });
	get_host_data(const_array_ref(z));
	other.join();

	CHECK( runs == 1 );
	CHECK( read(y) == value_list{ 2, 4, 6 } );
	CHECK( read(z) == value_list{ 1, 4, 9 } );
}
