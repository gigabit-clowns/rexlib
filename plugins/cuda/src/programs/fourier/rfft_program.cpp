// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../libraries/cufft/fft/cufft_fft.hpp"
#include "../../skeletons/fourier/real_to_complex_fourier_transform.hpp"
#include "../../skeletons/fourier/fourier_program_builder.hpp"

#include <rexlib/ops/fourier/rfft_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	rfft,
	fourier_program_builder<
		ops::rfft_operation,
		real_to_complex_fourier_transform<cufft_fft>
	>
);

} // namespace cuda
} // namespace rexlib
