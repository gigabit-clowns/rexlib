// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <loops/element_index_tags.hpp>
#include <skeletons/elementwise/parametric_functor_elementwise_launchers.hpp>

#include <rexlib/backends/portable/programs/creation/arange_functor.hpp>
#include <rexlib/backends/portable/programs/creation/linspace_functor.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/ops/creation/arange_operation.hpp>
#include <rexlib/ops/creation/linspace_operation.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

using namespace rexlib;

namespace
{

/// The types of the inputs of an operation without any.
std::vector<numerical_type> make_no_input_types(numerical_type /*pivot*/)
{
	return {};
}

} // anonymous namespace

TEST_CASE(
	"the binders of arange should be those of the types it takes",
	"[creation][launch_table]"
)
{
	const auto count = cuda::check_launch_table(
		ops::arange_operation(
			scalar_value(std::int32_t(0)),
			scalar_value(std::int32_t(1)),
			4
		),
		cuda::parametric_functor_elementwise_launchers<
			ops::arange_operation,
			portable::arange_functor,
			cuda::core_index_tag,
			scalar_value,
			scalar_value
		>::get(),
		&make_no_input_types
	);

	CHECK( count == 11 );
}

TEST_CASE(
	"the binders of linspace should be those of the types it takes",
	"[creation][launch_table]"
)
{
	const auto count = cuda::check_launch_table(
		ops::linspace_operation(scalar_value(0.0), scalar_value(1.0), 4),
		cuda::parametric_functor_elementwise_launchers<
			ops::linspace_operation,
			portable::linspace_functor,
			cuda::core_index_tag,
			scalar_value,
			scalar_value,
			std::size_t,
			bool
		>::get(),
		&make_no_input_types
	);

	CHECK( count == 6 );
}
