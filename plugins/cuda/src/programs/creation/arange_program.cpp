// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../loops/element_index_tags.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/parametric_functor_elementwise_launchers.hpp" // editorconfig-checker-disable-line

#include <rexlib/backends/portable/programs/creation/arange_functor.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/ops/creation/arange_operation.hpp>

#include <tuple>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Reads what the functor of an arange is constructed from: the first
/// value and the step.
struct arange_functor_arguments
{
	std::tuple<scalar_value, scalar_value> operator()(
		const ops::arange_operation &operation
	) const
	{
		return std::make_tuple(operation.get_start(), operation.get_step());
	}
};

} // anonymous namespace

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	arange,
	elementwise_program_builder<
		ops::arange_operation,
		parametric_functor_elementwise_launchers<
			ops::arange_operation,
			portable::arange_functor,
			core_index_tag,
			scalar_value,
			scalar_value
		>,
		arange_functor_arguments
	>
);

} // namespace cuda
} // namespace rexlib
