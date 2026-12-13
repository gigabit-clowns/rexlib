// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../libraries/cufft/fft/cufft_fft.hpp"
#include "../../skeletons/fourier/complex_fourier_transform.hpp"
#include "../../skeletons/fourier/fourier_program_builder.hpp"

#include <rexlib/ops/fourier/fft_operation.hpp>

namespace rexlib
{
namespace cuda
{

// A real operand is widened into the output and transformed there, as on
// the CPU, so one transform serves both.
REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	fft,
	fourier_program_builder<
		ops::fft_operation,
		forward_complex_fourier_transform<cufft_fft>
	>
);

} // namespace cuda
} // namespace rexlib
