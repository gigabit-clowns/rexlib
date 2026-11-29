// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/fourier/fft_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/fourier/complex_fourier_transform.hpp>
#include <backends/cpu/skeletons/fourier/fourier_program_builder.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <backends/cpu/libraries/pocketfft/fft/fourier_transform_support.hpp>
#include <backends/cpu/libraries/pocketfft/fft/pocketfft_fft.hpp>

namespace rexlib
{
namespace cpu
{

// A real operand takes the same path as a complex one. It is widened into the
// output and transformed there, which is what lets one transform serve both
// and is why the full spectrum is stored: half of it is redundant, but
// storing only that half is what rfft is for.
REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	fft,
	fourier_program_builder<
		ops::fft_operation,
		forward_complex_fourier_transform<pocketfft_fft>,
		fourier_transform_support
	>
);

} // namespace cpu
} // namespace rexlib
