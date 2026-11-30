// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/fourier/fftshift_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/roll/roll_program_builder.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

namespace
{

// Moves the zero frequency (index 0) to the middle of the spectrum, at
// index n/2, so an axis of extent n is shifted forward by that amount.
struct fftshift_shift_policy
{
	static std::size_t shift_amount(std::size_t extent) noexcept
	{
		return extent / 2;
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	fftshift,
	roll_program_builder<ops::fftshift_operation, fftshift_shift_policy>
);

} // namespace cpu
} // namespace rexlib
