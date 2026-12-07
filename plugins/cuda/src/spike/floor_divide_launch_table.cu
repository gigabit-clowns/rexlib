// SPDX-License-Identifier: GPL-3.0-only

#include "portable/functors.hpp"
#include "contiguous_launch.hpp"

namespace rexlib
{
namespace cuda
{
namespace spike
{

// No entry for the boolean and complex types. The int32 entry of add is
// instantiated here a second time, to see what two translation units with
// the same kernel link into.
const binary_launch_table floor_divide_launch_table = {{
	nullptr,
	&launch_contiguous<portable::floor_divide_functor, char>,
	&launch_contiguous<portable::floor_divide_functor, std::int8_t>,
	&launch_contiguous<portable::floor_divide_functor, std::uint8_t>,
	&launch_contiguous<portable::floor_divide_functor, std::int16_t>,
	&launch_contiguous<portable::floor_divide_functor, std::uint16_t>,
	&launch_contiguous<portable::floor_divide_functor, std::int32_t>,
	&launch_contiguous<portable::floor_divide_functor, std::uint32_t>,
	&launch_contiguous<portable::floor_divide_functor, std::int64_t>,
	&launch_contiguous<portable::floor_divide_functor, std::uint64_t>,
	&launch_contiguous<portable::floor_divide_functor, half_bits>,
	&launch_contiguous<portable::floor_divide_functor, float>,
	&launch_contiguous<portable::floor_divide_functor, double>,
	nullptr,
	nullptr,
	nullptr
}};

extern const binary_launcher duplicated_add_int32_launcher;
const binary_launcher duplicated_add_int32_launcher =
	&launch_contiguous<portable::add_functor, std::int32_t>;

} // namespace spike
} // namespace cuda
} // namespace rexlib
