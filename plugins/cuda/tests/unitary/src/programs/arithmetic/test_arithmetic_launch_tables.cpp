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

#include <rexlib/core/numerical/numerical_type.hpp>

#include <vector>

using namespace rexlib;

namespace
{

/// The inputs of an operation on a complex operand and a real one.
std::vector<numerical_type> make_complex_by_real_types(numerical_type pivot)
{
	return { pivot, make_real(pivot) };
}

/// The inputs of an operation on a real operand and a complex one.
std::vector<numerical_type> make_real_by_complex_types(numerical_type pivot)
{
	return { pivot, make_complex(pivot) };
}

} // anonymous namespace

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
	"the launchers of divide should include a complex dividend with a real "
	"divisor",
	"[arithmetic][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::divide_operation,
		portable::divide_functor
	>(make_complex_by_real_types, 1);

	CHECK( count == 3 );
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
	"the launchers of multiply should include a complex factor with a real "
	"one, in either order",
	"[arithmetic][launch_table]"
)
{
	const auto complex_by_real_count = cuda::check_functor_launch_table<
		ops::multiply_operation,
		portable::multiply_functor
	>(make_complex_by_real_types, 1);
	const auto real_by_complex_count = cuda::check_functor_launch_table<
		ops::multiply_operation,
		portable::multiply_functor
	>(make_real_by_complex_types, 2);

	CHECK( complex_by_real_count == 3 );
	CHECK( real_by_complex_count == 3 );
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
