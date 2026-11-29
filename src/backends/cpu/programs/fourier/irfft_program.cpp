// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/fourier/irfft_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/fourier/complex_to_real_fourier_transform.hpp>
#include <backends/cpu/skeletons/fourier/fourier_program_builder.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <backends/cpu/libraries/pocketfft/fft/fourier_transform_support.hpp>
#include <backends/cpu/libraries/pocketfft/fft/pocketfft_fft.hpp>

namespace rexlib
{
namespace cpu
{

// The restored extent comes from the output, which the operation signature
// sized from the extent the operation carries.
REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	irfft,
	fourier_program_builder<
		ops::irfft_operation,
		complex_to_real_fourier_transform<pocketfft_fft>,
		fourier_transform_support
	>
);

} // namespace cpu
} // namespace rexlib
