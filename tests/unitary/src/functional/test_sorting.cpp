// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/sorting.hpp>

#include <rexlib/ops/sorting/argsort_operation.hpp>
#include <rexlib/ops/sorting/sort_operation.hpp>
#include <rexlib/ops/sorting/top_k_operation.hpp>

#include "fixtures/verb_dispatch_fixture.hpp"

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using namespace rexlib::ops;
using rexlib::test::verb_dispatch_fixture;
using trompeloeil::_;

namespace
{

std::size_t count_of_top_k(const operation &op)
{
	const auto *typed = dynamic_cast<const top_k_operation*>(&op);
	return typed ? typed->get_parameters().get_count() : 0;
}

} // anonymous namespace

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"sort dispatches a sort_operation carrying the resolved axis",
	"[array_sorting]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	const array x_array = make_operand(x_storage);
	const const_array_ref x = x_array;

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<sort_operation>(_1) )
		.WITH( _2.size() == 1 )
		.WITH( _3.size() == 1 )
		.LR_WITH( in_session(_4) )
		.LR_WITH( storage_of(_3, 0) == x_storage.get() )
		.WITH(
			axes_of<sort_operation>(_1) == std::vector<std::size_t>{ 1 }
		);

	sort(x, -1, context);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"sort hands the output it is given to the dispatcher and returns it",
	"[array_sorting]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	std::shared_ptr<mock_buffer> out_storage;
	const array x_array = make_operand(x_storage);
	array out = make_operand(out_storage);
	const const_array_ref x = x_array;

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<sort_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == out_storage.get() );

	const auto result = sort(x, 0, context, &out);

	CHECK( result.get_storage() == out_storage.get() );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"sort rejects an axis its operand does not have",
	"[array_sorting]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	const array x_array = make_operand(x_storage);
	const const_array_ref x = x_array;

	CHECK_THROWS_AS( sort(x, 2, context), std::out_of_range );
	CHECK_THROWS_AS( sort(x, -3, context), std::out_of_range );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"argsort dispatches an argsort_operation carrying the resolved axis",
	"[array_sorting]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	const array x_array = make_operand(x_storage);
	const const_array_ref x = x_array;

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<argsort_operation>(_1) )
		.WITH( _2.size() == 1 )
		.WITH( _3.size() == 1 )
		.LR_WITH( in_session(_4) )
		.LR_WITH( storage_of(_3, 0) == x_storage.get() )
		.WITH(
			axes_of<argsort_operation>(_1) == std::vector<std::size_t>{ 1 }
		);

	argsort(x, -1, context);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"argsort hands the output it is given to the dispatcher and returns it",
	"[array_sorting]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	std::shared_ptr<mock_buffer> out_storage;
	const array x_array = make_operand(x_storage);
	array out = make_operand(out_storage, numerical_type::int64);
	const const_array_ref x = x_array;

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<argsort_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == out_storage.get() );

	const auto result = argsort(x, 0, context, &out);

	CHECK( result.get_storage() == out_storage.get() );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"argsort rejects an axis its operand does not have",
	"[array_sorting]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	const array x_array = make_operand(x_storage);
	const const_array_ref x = x_array;

	CHECK_THROWS_AS( argsort(x, 2, context), std::out_of_range );
	CHECK_THROWS_AS( argsort(x, -3, context), std::out_of_range );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"top_k dispatches a top_k_operation carrying the resolved axis and the "
	"count, with two outputs and one input",
	"[array_sorting]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	const array x_array = make_operand(x_storage);
	const const_array_ref x = x_array;

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<top_k_operation>(_1) )
		.WITH( _2.size() == 2 )
		.WITH( _3.size() == 1 )
		.LR_WITH( in_session(_4) )
		.LR_WITH( storage_of(_3, 0) == x_storage.get() )
		.WITH(
			axes_of<top_k_operation>(_1) == std::vector<std::size_t>{ 1 }
		)
		.WITH( count_of_top_k(_1) == 2 );

	top_k(x, 2, -1, context);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"top_k hands the outputs it is given to the dispatcher and returns them",
	"[array_sorting]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	std::shared_ptr<mock_buffer> values_storage;
	std::shared_ptr<mock_buffer> indices_storage;
	const array x_array = make_operand(x_storage);
	array values = make_operand(values_storage);
	array indices = make_operand(indices_storage, numerical_type::int64);
	const const_array_ref x = x_array;

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<top_k_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == values_storage.get() )
		.LR_WITH( storage_of(_2, 1) == indices_storage.get() );

	const auto result = top_k(x, 3, 0, context, &values, &indices);

	CHECK( result.first.get_storage() == values_storage.get() );
	CHECK( result.second.get_storage() == indices_storage.get() );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"top_k rejects an axis its operand does not have",
	"[array_sorting]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	const array x_array = make_operand(x_storage);
	const const_array_ref x = x_array;

	CHECK_THROWS_AS( top_k(x, 1, 2, context), std::out_of_range );
	CHECK_THROWS_AS( top_k(x, 1, -3, context), std::out_of_range );
}
