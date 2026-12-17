// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_transfer.hpp"
#include "match_ctf_slices_launchers.hpp"

#include "../../skeletons/central_slice/slice_matching_rows_launch.hpp"

namespace rexlib
{
namespace cuda
{

slice_matching_rows_launcher match_ctf_slices_rows_launchers::find(
	numerical_type real_type
) noexcept
{
	switch (real_type)
	{
	case numerical_type::float32:
		return &launch_slice_matching_rows<float, ctf_transfer>;
	case numerical_type::float64:
		return &launch_slice_matching_rows<double, ctf_transfer>;
	default:
		return nullptr;
	}
}

} // namespace cuda
} // namespace rexlib
