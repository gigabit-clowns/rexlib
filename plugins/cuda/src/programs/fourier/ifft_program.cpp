// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../libraries/cufft/fft/cufft_fft.hpp"
#include "../../skeletons/fourier/complex_fourier_transform.hpp"
#include "../../skeletons/fourier/fourier_program_builder.hpp"

#include <rexlib/ops/fourier/ifft_operation.hpp>

namespace rexlib
{
namespace cuda
{

// The plans of fft serve it too: cuFFT takes the direction with each
// transform.
REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	ifft,
	fourier_program_builder<
		ops::ifft_operation,
		inverse_complex_fourier_transform<cufft_fft>
	>
);

} // namespace cuda
} // namespace rexlib
