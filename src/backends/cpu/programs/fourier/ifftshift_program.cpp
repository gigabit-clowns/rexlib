// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/fourier/ifftshift_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/roll/roll_program_builder.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

namespace
{

// The inverse of fftshift: undoes a forward shift of n/2 by shifting
// backward by the same amount, i.e. forward by n - n/2. The two formulas
// agree for even extents and differ by one for odd ones, matching
// fftshift/ifftshift only differing on axes of odd extent.
struct ifftshift_shift_policy
{
	static std::size_t shift_amount(std::size_t extent) noexcept
	{
		return extent - extent / 2;
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	ifftshift,
	roll_program_builder<ops::ifftshift_operation, ifftshift_shift_policy>
);

} // namespace cpu
} // namespace rexlib
