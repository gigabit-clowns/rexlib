// SPDX-License-Identifier: GPL-3.0-only

#include "insert_slices_launchers.hpp"
#include "unit_sample_weight.hpp"

#include "../../skeletons/central_slice/slice_insertion_prepare_launch.hpp"

namespace rexlib
{
namespace cuda
{

slice_insertion_prepare_launcher insert_slices_prepare_launchers::find(
	numerical_type real_type
) noexcept
{
	switch (real_type)
	{
	case numerical_type::float32:
		return &launch_slice_preparation<float, unit_sample_weight>;
	case numerical_type::float64:
		return &launch_slice_preparation<double, unit_sample_weight>;
	default:
		return nullptr;
	}
}

} // namespace cuda
} // namespace rexlib
