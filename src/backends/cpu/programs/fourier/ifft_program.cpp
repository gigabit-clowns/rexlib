// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/fourier/ifft_operation.hpp>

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

// The same transform as fft, run the other way round and divided by the
// number of samples that reached each value, which is what makes the two undo
// one another.
REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	ifft,
	fourier_program_builder<
		ops::ifft_operation,
		inverse_complex_fourier_transform<pocketfft_fft>,
		fourier_transform_support
	>
);

} // namespace cpu
} // namespace rexlib
