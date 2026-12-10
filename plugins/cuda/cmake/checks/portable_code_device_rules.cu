// SPDX-License-Identifier: GPL-3.0-only

// A kernel that adds, with rexlib's portable code, two values whose sum is
// marked for the device only when REXLIB_CUDA_CHECK_MARKED is defined.
// Without it the call that breaks the rules of the device is the one inside
// rexlib's header, which is where the build has to see it.

#define REXLIB_PORTABLE_FUNCTION __host__ __device__

#include <rexlib/backends/portable/numerical/arithmetic.hpp>

#ifdef REXLIB_CUDA_CHECK_MARKED
	#define REXLIB_CUDA_CHECK_FUNCTION __host__ __device__
#else
	#define REXLIB_CUDA_CHECK_FUNCTION
#endif

struct checked_value
{
};

REXLIB_CUDA_CHECK_FUNCTION inline
checked_value operator+(checked_value, checked_value) noexcept
{
	return {};
}

__global__ void check_portable_code_device_rules()
{
	rexlib::portable::sum_of(checked_value(), checked_value());
}
