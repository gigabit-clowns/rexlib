// SPDX-License-Identifier: GPL-3.0-only

#include "take_along_axis_launchers.hpp"

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/lookup/lookup_program_builder.hpp"

#include <rexlib/ops/indexing/take_along_axis_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	take_along_axis,
	lookup_program_builder<
		ops::take_along_axis_operation,
		take_along_axis_launchers
	>
);

} // namespace cuda
} // namespace rexlib
