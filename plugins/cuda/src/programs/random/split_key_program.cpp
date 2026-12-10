// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../loops/element_index_tags.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/random/fold_in_key_functor.hpp>
#include <rexlib/ops/random/split_key_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	split_key,
	elementwise_program_builder<
		ops::split_key_operation,
		functor_elementwise_launchers<
			ops::split_key_operation,
			portable::fold_in_key_functor,
			core_index_tag
		>
	>
);

} // namespace cuda
} // namespace rexlib
