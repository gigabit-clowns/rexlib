// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/ndarray/array_wait.hpp>

#include "../../fixtures/deferred_fixture.hpp"

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/creation.hpp>

using namespace rexlib;

TEST_CASE_METHOD(
	deferred_fixture,
	"wait should run the pending reads and the pending write of an array",
	"[array_wait][deferred]"
)
{
	auto x = make_array({ 1, 2, 3 });
	fill(x, 5.0F, context);
	const auto y = copy(x, context);
	REQUIRE( is_pending(x) );
	REQUIRE( is_pending(y) );

	rexlib::wait(x);

	CHECK_FALSE( is_pending(x) );
	CHECK_FALSE( is_pending(y) );
}
