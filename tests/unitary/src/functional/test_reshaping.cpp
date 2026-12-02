// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/functional/reshaping.hpp>

#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/ops/assignment/copy_operation.hpp>

#include "fixtures/verb_dispatch_fixture.hpp"

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::ops;
using Catch::Generators::table;
using trompeloeil::_;
using rexlib::test::verb_dispatch_fixture;

namespace
{

array make_array(
	const std::shared_ptr<mock_buffer> &storage,
	std::vector<std::size_t> extents
)
{
	return array(
		storage,
		array_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			numerical_type::float32
		)
	);
}

std::vector<std::size_t> extents_of(const array_descriptor &descriptor)
{
	std::vector<std::size_t> extents;
	descriptor.get_layout().get_extents(extents);
	return extents;
}

std::vector<std::ptrdiff_t> strides_of(const array_descriptor &descriptor)
{
	std::vector<std::ptrdiff_t> strides;
	descriptor.get_layout().get_strides(strides);
	return strides;
}

} // anonymous namespace

TEST_CASE(
	"transpose should reverse the axes of an array",
	"[array_reshaping]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	auto x = make_array(storage, {2, 3, 4});

	const auto result = transpose(x);

	CHECK( result.get_storage() == storage.get() );
	CHECK( extents_of(result.get_descriptor()) ==
		std::vector<std::size_t>{4, 3, 2} );
	CHECK( strides_of(result.get_descriptor()) ==
		std::vector<std::ptrdiff_t>{1, 4, 12} );
	CHECK( result.get_descriptor().get_data_type() ==
		numerical_type::float32 );
}

TEST_CASE(
	"a read-only view should share the storage of its input",
	"[array_reshaping]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	const auto x = make_array(storage, {2, 3});

	const auto result = transpose(x);

	CHECK( result.get_storage() == storage.get() );
	CHECK( extents_of(result.get_descriptor()) ==
		std::vector<std::size_t>{3, 2} );
}

TEST_CASE(
	"permute_axes should reorder the axes of an array",
	"[array_reshaping]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	auto x = make_array(storage, {2, 3, 4});

	SECTION( "with a valid order" )
	{
		const std::vector<std::size_t> order = {1, 2, 0};
		const auto result = permute_axes(x, make_span(order));

		CHECK( result.get_storage() == storage.get() );
		CHECK( extents_of(result.get_descriptor()) ==
			std::vector<std::size_t>{3, 4, 2} );
		CHECK( strides_of(result.get_descriptor()) ==
			std::vector<std::ptrdiff_t>{4, 1, 12} );
	}

	SECTION( "with an invalid order" )
	{
		const std::vector<std::size_t> order = {1, 1, 0};
		CHECK_THROWS_AS(
			permute_axes(x, make_span(order)),
			std::invalid_argument
		);
	}
}

TEST_CASE(
	"swap_axes should exchange two axes of an array",
	"[array_reshaping]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	auto x = make_array(storage, {2, 3, 4});

	const auto result = swap_axes(x, 0, -1);

	CHECK( extents_of(result.get_descriptor()) ==
		std::vector<std::size_t>{4, 3, 2} );
	CHECK( strides_of(result.get_descriptor()) ==
		std::vector<std::ptrdiff_t>{1, 4, 12} );
	CHECK_THROWS_AS( swap_axes(x, 0, 3), std::out_of_range );
}

TEST_CASE(
	"matrix_transpose should exchange the last two axes",
	"[array_reshaping]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	auto x = make_array(storage, {2, 3, 4});

	const auto result = matrix_transpose(x);

	CHECK( extents_of(result.get_descriptor()) ==
		std::vector<std::size_t>{2, 4, 3} );
	CHECK( strides_of(result.get_descriptor()) ==
		std::vector<std::ptrdiff_t>{12, 1, 4} );

	auto vector = make_array(storage, {5});
	CHECK_THROWS_AS( matrix_transpose(vector), std::out_of_range );
}

TEST_CASE(
	"move_axis should move one axis of an array",
	"[array_reshaping]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	auto x = make_array(storage, {2, 3, 4, 5});

	SECTION( "towards the end" )
	{
		const auto result = move_axis(x, 0, -1);
		CHECK( extents_of(result.get_descriptor()) ==
			std::vector<std::size_t>{3, 4, 5, 2} );
		CHECK( strides_of(result.get_descriptor()) ==
			std::vector<std::ptrdiff_t>{20, 5, 1, 60} );
	}

	SECTION( "towards the beginning" )
	{
		const auto result = move_axis(x, 2, 0);
		CHECK( extents_of(result.get_descriptor()) ==
			std::vector<std::size_t>{4, 2, 3, 5} );
	}

	SECTION( "out of bounds" )
	{
		std::ptrdiff_t source;
		std::ptrdiff_t destination;
		std::tie(source, destination) = GENERATE(
			table<std::ptrdiff_t, std::ptrdiff_t>({
				{4, 0},
				{0, -5}
			})
		);

		CHECK_THROWS_AS( move_axis(x, source, destination), std::out_of_range );
	}
}

TEST_CASE(
	"matrix_diagonal should view the diagonal of matrices",
	"[array_reshaping]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	auto x = make_array(storage, {2, 3, 4});

	const auto result = matrix_diagonal(x);

	CHECK( result.get_storage() == storage.get() );
	CHECK( extents_of(result.get_descriptor()) ==
		std::vector<std::size_t>{2, 3} );
	CHECK( strides_of(result.get_descriptor()) ==
		std::vector<std::ptrdiff_t>{12, 5} );
	CHECK_THROWS_AS( matrix_diagonal(x, 2, -1), std::invalid_argument );
}

TEST_CASE(
	"squeeze should remove axes of extent one",
	"[array_reshaping]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	auto x = make_array(storage, {1, 3, 1, 4});

	SECTION( "every one of them" )
	{
		const auto result = squeeze(x);
		CHECK( extents_of(result.get_descriptor()) ==
			std::vector<std::size_t>{3, 4} );
	}

	SECTION( "the named ones" )
	{
		const std::vector<std::ptrdiff_t> axes = {-2};
		const auto result = squeeze(x, make_span(axes));
		CHECK( extents_of(result.get_descriptor()) ==
			std::vector<std::size_t>{1, 3, 4} );
		CHECK( strides_of(result.get_descriptor()) ==
			std::vector<std::ptrdiff_t>{12, 4, 1} );
	}

	SECTION( "an axis whose extent is not one" )
	{
		const std::vector<std::ptrdiff_t> axes = {1};
		CHECK_THROWS_AS( squeeze(x, make_span(axes)), std::invalid_argument );
	}

	SECTION( "an axis named twice" )
	{
		const std::vector<std::ptrdiff_t> axes = {0, -4};
		CHECK_THROWS_AS( squeeze(x, make_span(axes)), std::invalid_argument );
	}
}

TEST_CASE(
	"expand_dims should insert an axis of extent one",
	"[array_reshaping]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	auto x = make_array(storage, {3, 4});

	SECTION( "within bounds" )
	{
		std::ptrdiff_t axis;
		std::vector<std::size_t> expected;
		std::tie(axis, expected) = GENERATE(
			table<std::ptrdiff_t, std::vector<std::size_t>>({
				{0, {1, 3, 4}},
				{1, {3, 1, 4}},
				{2, {3, 4, 1}},
				{-1, {3, 4, 1}},
				{-2, {3, 1, 4}},
				{-3, {1, 3, 4}}
			})
		);

		CHECK( extents_of(expand_dims(x, axis).get_descriptor()) == expected );
	}

	SECTION( "out of bounds" )
	{
		const auto axis = GENERATE(std::ptrdiff_t(3), std::ptrdiff_t(-4));

		CHECK_THROWS_AS( expand_dims(x, axis), std::out_of_range );
	}
}

TEST_CASE(
	"broadcast_to should repeat axes with a null stride",
	"[array_reshaping]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	auto x = make_array(storage, {3, 1});

	const std::vector<std::size_t> extents = {2, 3, 4};
	const auto result = broadcast_to(x, make_span(extents));

	CHECK( result.get_storage() == storage.get() );
	CHECK( extents_of(result.get_descriptor()) == extents );
	CHECK( strides_of(result.get_descriptor()) ==
		std::vector<std::ptrdiff_t>{0, 1, 0} );

	const std::vector<std::size_t> incompatible = {2, 4};
	CHECK_THROWS_AS(
		broadcast_to(x, make_span(incompatible)),
		std::invalid_argument
	);
}

TEST_CASE(
	"a view of an uninitialized array should throw",
	"[array_reshaping]"
)
{
	array x;
	const array y;

	CHECK_THROWS_AS( transpose(x), std::invalid_argument );
	CHECK_THROWS_AS( transpose(y), std::invalid_argument );
	CHECK_THROWS_AS( squeeze(x), std::invalid_argument );
	CHECK_THROWS_AS( expand_dims(x, 0), std::invalid_argument );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"reshape should return a view without allocating or dispatching "
	"when the layout allows it",
	"[array_reshaping]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	auto x = make_array(storage, {2, 3, 4});

	const std::vector<std::size_t> extents = {6, 2, 2};
	const auto result = reshape(x, make_span(extents), context);

	CHECK( result.get_storage() == storage.get() );
	CHECK( extents_of(result.get_descriptor()) == extents );
	CHECK( strides_of(result.get_descriptor()) ==
		std::vector<std::ptrdiff_t>{4, 2, 1} );

	const auto flat = flatten(x, context);
	CHECK( flat.get_storage() == storage.get() );
	CHECK( extents_of(flat.get_descriptor()) ==
		std::vector<std::size_t>{24} );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"reshape should throw when the element count changes",
	"[array_reshaping]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	auto x = make_array(storage, {2, 3});

	const std::vector<std::size_t> extents = {4, 2};
	CHECK_THROWS_AS(
		reshape(x, make_span(extents), context),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		reshape_copy(x, make_span(extents), context),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"reshape should copy when the layout does not allow a view",
	"[array_reshaping]"
)
{
	const auto source_buffer = std::make_shared<mock_buffer>();
	const auto buffer = std::make_shared<mock_buffer>();
	auto x = make_array(source_buffer, {2, 3});
	auto transposed = transpose(x);

	ALLOW_CALL(*device_allocator, get_max_alignment())
		.RETURN(std::size_t(256));
	REQUIRE_CALL(
		*device_allocator,
		allocate(_, _, default_queue.get(), _)
	)
		.RETURN(buffer);

	const std::vector<std::size_t> transposed_extents = {3, 2};
	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<copy_operation>(_1) )
		.WITH( _2.size() == 1 )
		.WITH( _3.size() == 1 )
		.LR_WITH( storage_of(_2, 0) == buffer.get() )
		.LR_WITH( storage_of(_3, 0) == source_buffer.get() )
		.LR_WITH(
			_2[0].get_descriptor().get_layout().extents_equal(
				make_span(transposed_extents)
			)
		)
		.LR_WITH( in_session(_4) );

	const auto result = flatten(transposed, context);

	CHECK( result.get_storage() == buffer.get() );
	CHECK( extents_of(result.get_descriptor()) ==
		std::vector<std::size_t>{6} );
	CHECK( strides_of(result.get_descriptor()) ==
		std::vector<std::ptrdiff_t>{1} );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"reshape_copy should copy even when the layout allows a view",
	"[array_reshaping]"
)
{
	const auto source_buffer = std::make_shared<mock_buffer>();
	const auto buffer = std::make_shared<mock_buffer>();
	auto x = make_array(source_buffer, {2, 3});

	ALLOW_CALL(*device_allocator, get_max_alignment())
		.RETURN(std::size_t(256));
	REQUIRE_CALL(
		*device_allocator,
		allocate(_, _, default_queue.get(), _)
	)
		.RETURN(buffer);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<copy_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == buffer.get() )
		.LR_WITH( storage_of(_3, 0) == source_buffer.get() );

	const std::vector<std::size_t> extents = {3, 2};
	const auto result = reshape_copy(x, make_span(extents), context);

	CHECK( result.get_storage() == buffer.get() );
	CHECK( extents_of(result.get_descriptor()) == extents );
}
