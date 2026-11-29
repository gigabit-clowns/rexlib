// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/fourier/rfft_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/fourier/fourier_program_builder.hpp>
#include <backends/cpu/skeletons/fourier/real_to_complex_fourier_transform.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <backends/cpu/libraries/pocketfft/fft/fourier_transform_support.hpp>
#include <backends/cpu/libraries/pocketfft/fft/pocketfft_fft.hpp>

namespace rexlib
{
namespace cpu
{

// Only the last transformed axis is halved, every other one keeping its
// extent, which is the shape the operation's signature deduced and the one
// pocketfft writes.
REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	rfft,
	fourier_program_builder<
		ops::rfft_operation,
		real_to_complex_fourier_transform<pocketfft_fft>,
		fourier_transform_support
	>
);

} // namespace cpu
} // namespace rexlib
