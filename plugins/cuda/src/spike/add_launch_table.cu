// SPDX-License-Identifier: GPL-3.0-only

#include "portable/functors.hpp"
#include "contiguous_launch.hpp"

namespace rexlib
{
namespace cuda
{
namespace spike
{

const binary_launch_table add_launch_table =
	REXLIB_CUDA_SPIKE_LAUNCH_TABLE(portable::add_functor);

} // namespace spike
} // namespace cuda
} // namespace rexlib
