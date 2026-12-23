// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/functional/view.hpp>

#include "../fixtures/deferred_fixture.hpp"

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/functional/creation.hpp>

#include <vector>

using namespace rexlib;

using value_list = std::vector<float32_t>;

TEST_CASE_METHOD(
	deferred_fixture,
	"subarray should give a view whose pending write a read of its base "
	"waits for",
	"[array_view][deferred]"
)
{
	auto base = make_array({ 1, 2, 3, 4 });
	const dynamic_subscript tail = slice(2, 2, 1);
	auto view = subarray(base, make_span(&tail, 1));
	fill(view, 5.0F, context);
	REQUIRE( is_pending(base) );

	CHECK( read(base) == value_list{ 1, 2, 5, 5 } );
}

TEST_CASE_METHOD(
	deferred_fixture,
	"subarray should give a view that waits for the pending write of its "
	"base",
	"[array_view][deferred]"
)
{
	auto base = make_array({ 1, 2, 3, 4 });
	const dynamic_subscript tail = slice(2, 2, 1);
	const auto view = subarray(base, make_span(&tail, 1));
	fill(base, 5.0F, context);
	REQUIRE( is_pending(view) );

	CHECK( read(view) == value_list{ 5, 5 } );
}
