// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/indexing.hpp>

#include <rexlib/ops/indexing/take_along_axis_operation.hpp>

#include "fixtures/verb_dispatch_fixture.hpp"

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using namespace rexlib::ops;
using rexlib::test::verb_dispatch_fixture;
using trompeloeil::_;

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"take_along_axis dispatches a take_along_axis_operation carrying the "
	"resolved axis, with both inputs in order",
	"[array_indexing]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	std::shared_ptr<mock_buffer> indices_storage;
	const array x_array = make_operand(x_storage);
	const array indices_array =
		make_operand(indices_storage, numerical_type::int64);
	const const_array_ref x = x_array;
	const const_array_ref indices = indices_array;

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<take_along_axis_operation>(_1) )
		.WITH( _2.size() == 1 )
		.WITH( _3.size() == 2 )
		.LR_WITH( in_session(_4) )
		.LR_WITH( storage_of(_3, 0) == x_storage.get() )
		.LR_WITH( storage_of(_3, 1) == indices_storage.get() )
		.WITH(
			axes_of<take_along_axis_operation>(_1) ==
				std::vector<std::size_t>{ 1 }
		);

	take_along_axis(x, indices, -1, context, nullptr);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"take_along_axis rejects an axis its operands do not have",
	"[array_indexing]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	std::shared_ptr<mock_buffer> indices_storage;
	const array x_array = make_operand(x_storage);
	const array indices_array =
		make_operand(indices_storage, numerical_type::int64);
	const const_array_ref x = x_array;
	const const_array_ref indices = indices_array;

	CHECK_THROWS_AS(
		take_along_axis(x, indices, 7, context, nullptr),
		std::out_of_range
	);
}
