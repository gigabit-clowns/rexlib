// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <rexlib/backends/portable/programs/arithmetic/abs_functor.hpp>
#include <rexlib/backends/portable/programs/arithmetic/add_functor.hpp>
#include <rexlib/backends/portable/programs/arithmetic/divide_functor.hpp>
#include <rexlib/backends/portable/programs/arithmetic/divmod_functor.hpp>
#include <rexlib/backends/portable/programs/arithmetic/floor_divide_functor.hpp>
#include <rexlib/backends/portable/programs/arithmetic/modulo_functor.hpp>
#include <rexlib/backends/portable/programs/arithmetic/multiply_functor.hpp>
#include <rexlib/backends/portable/programs/arithmetic/negate_functor.hpp>
#include <rexlib/backends/portable/programs/arithmetic/sign_functor.hpp>
#include <rexlib/backends/portable/programs/arithmetic/subtract_functor.hpp>
#include <rexlib/ops/arithmetic/abs_operation.hpp>
#include <rexlib/ops/arithmetic/add_operation.hpp>
#include <rexlib/ops/arithmetic/divide_operation.hpp>
#include <rexlib/ops/arithmetic/divmod_operation.hpp>
#include <rexlib/ops/arithmetic/floor_divide_operation.hpp>
#include <rexlib/ops/arithmetic/modulo_operation.hpp>
#include <rexlib/ops/arithmetic/multiply_operation.hpp>
#include <rexlib/ops/arithmetic/negate_operation.hpp>
#include <rexlib/ops/arithmetic/sign_operation.hpp>
#include <rexlib/ops/arithmetic/subtract_operation.hpp>

using namespace rexlib;

TEST_CASE(
	"the launchers of abs should be those of the types it takes",
	"[arithmetic][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::abs_operation,
		portable::abs_functor
	>();

	CHECK( count == 14 );
}

TEST_CASE(
	"the launchers of add should be those of the types it takes",
	"[arithmetic][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::add_operation,
		portable::add_functor
	>();

	CHECK( count == 16 );
}

TEST_CASE(
	"the launchers of divide should be those of the types it takes",
	"[arithmetic][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::divide_operation,
		portable::divide_functor
	>();

	CHECK( count == 15 );
}

TEST_CASE(
	"the launchers of divmod should be those of the types it takes",
	"[arithmetic][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::divmod_operation,
		portable::divmod_functor
	>();

	CHECK( count == 12 );
}

TEST_CASE(
	"the launchers of floor_divide should be those of the types it takes",
	"[arithmetic][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::floor_divide_operation,
		portable::floor_divide_functor
	>();

	CHECK( count == 12 );
}

TEST_CASE(
	"the launchers of modulo should be those of the types it takes",
	"[arithmetic][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::modulo_operation,
		portable::modulo_functor
	>();

	CHECK( count == 12 );
}

TEST_CASE(
	"the launchers of multiply should be those of the types it takes",
	"[arithmetic][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::multiply_operation,
		portable::multiply_functor
	>();

	CHECK( count == 16 );
}

TEST_CASE(
	"the launchers of negate should be those of the types it takes",
	"[arithmetic][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::negate_operation,
		portable::negate_functor
	>();

	CHECK( count == 10 );
}

TEST_CASE(
	"the launchers of sign should be those of the types it takes",
	"[arithmetic][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::sign_operation,
		portable::sign_functor
	>();

	CHECK( count == 14 );
}

TEST_CASE(
	"the launchers of subtract should be those of the types it takes",
	"[arithmetic][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::subtract_operation,
		portable::subtract_functor
	>();

	CHECK( count == 16 );
}
