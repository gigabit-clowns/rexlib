// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"
#include "../../skeletons/reduction/test_reducer_launch_table.hpp"

#include <programs/linalg/cross_launchers.hpp>
#include <programs/linalg/matrix_product_support.hpp>

#include <rexlib/backends/portable/programs/reduction/dot_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/vecdot_reducer.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/ops/linalg/cross_operation.hpp>
#include <rexlib/ops/linalg/matmul_operation.hpp>
#include <rexlib/ops/linalg/matvec_operation.hpp>
#include <rexlib/ops/linalg/vecdot_operation.hpp>
#include <rexlib/ops/linalg/vecmat_operation.hpp>
#include <rexlib/ops/parameters/axis_list.hpp>
#include <rexlib/ops/parameters/axis_selection.hpp>

#include <cstddef>
#include <vector>

using namespace rexlib;

TEST_CASE(
	"the launchers of vecdot should be those of the types it takes",
	"[linalg][launch_table]"
)
{
	// Vectors of three elements contracted along their only axis.
	const auto count = cuda::check_reducer_launch_table<
		portable::vecdot_reducer
	>(ops::vecdot_operation(ops::axis_list{ 0 }, false), { 3 });

	// The four signed and four unsigned integers, three floating point and
	// three complex types: no boolean, no character.
	CHECK( count == 14 );
}

TEST_CASE(
	"the launchers of cross should be those of the types it takes",
	"[linalg][launch_table]"
)
{
	// Two vectors of three components, along their only axis.
	const auto count = cuda::check_launch_table(
		ops::cross_operation(ops::axis_selection(ops::axis_list{ 0 })),
		cuda::cross_launchers::get(),
		[] (numerical_type pivot)
		{
			return std::vector<numerical_type>{ pivot, pivot };
		},
		{ 3 }
	);

	// The four signed and four unsigned integers, three floating point and
	// three complex types: no boolean, no character.
	CHECK( count == 14 );
}

TEST_CASE(
	"the launchers of the matrix products should be those of the types "
	"they take but the half precision ones",
	"[linalg][launch_table]"
)
{
	// Every input a stack of two of its cores, each two by two or two long.
	const std::vector<std::size_t> extents = { 2, 2 };

	// The fourteen types of vecdot, but float16 and complex float16.
	CHECK(
		(cuda::check_reducer_launch_table<
			portable::dot_reducer,
			cuda::no_index_tag,
			cuda::matrix_product_support
		>(ops::matmul_operation(), extents)) == 12
	);
	CHECK(
		(cuda::check_reducer_launch_table<
			portable::dot_reducer,
			cuda::no_index_tag,
			cuda::matrix_product_support
		>(ops::matvec_operation(), extents)) == 12
	);
	CHECK(
		(cuda::check_reducer_launch_table<
			portable::vecdot_reducer,
			cuda::no_index_tag,
			cuda::matrix_product_support
		>(ops::vecmat_operation(), extents)) == 12
	);
}
