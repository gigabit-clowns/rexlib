// SPDX-License-Identifier: GPL-3.0-only

#include "../../../dispatch/program_builder_registration_macros.hpp"
#include "../../../loops/element_index_tags.hpp"
#include "../../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../../skeletons/elementwise/parametric_functor_elementwise_launchers.hpp" // editorconfig-checker-disable-line

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_radial_count_3d_functor.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_count_3d_operation.hpp>

#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Reads what the functor of a count is constructed from: the extent of the
/// signal.
struct half_spectrum_radial_count_3d_functor_arguments
{
	std::tuple<std::size_t> operator()(
		const em::half_spectrum_radial_count_3d_operation &operation
	) const
	{
		return std::make_tuple(operation.get_parameters().get_extent());
	}
};

} // anonymous namespace

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	half_spectrum_radial_count_3d,
	elementwise_program_builder<
		em::half_spectrum_radial_count_3d_operation,
		parametric_functor_elementwise_launchers<
			em::half_spectrum_radial_count_3d_operation,
			portable::half_spectrum_radial_count_3d_functor,
			core_index_tag,
			std::size_t
		>,
		half_spectrum_radial_count_3d_functor_arguments
	>
);

} // namespace cuda
} // namespace rexlib
