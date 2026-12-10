// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../loops/element_index_tags.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/parametric_functor_elementwise_launchers.hpp" // editorconfig-checker-disable-line

#include <rexlib/backends/portable/programs/creation/linspace_functor.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/ops/creation/linspace_operation.hpp>

#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Reads what the functor of a linspace is constructed from: the ends of
/// the segment, the number of samples and whether the stop is one of them.
struct linspace_functor_arguments
{
	std::tuple<scalar_value, scalar_value, std::size_t, bool> operator()(
		const ops::linspace_operation &operation
	) const
	{
		return std::make_tuple(
			operation.get_start(),
			operation.get_stop(),
			operation.get_count(),
			operation.get_endpoint()
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	linspace,
	elementwise_program_builder<
		ops::linspace_operation,
		parametric_functor_elementwise_launchers<
			ops::linspace_operation,
			portable::linspace_functor,
			core_index_tag,
			scalar_value,
			scalar_value,
			std::size_t,
			bool
		>,
		linspace_functor_arguments
	>
);

} // namespace cuda
} // namespace rexlib
