// SPDX-License-Identifier: GPL-3.0-only

// A0 spike, E2. Compile probes: one std facility the CPU element kernels
// call, used inside a host-device function reached from a kernel.
// -DPROBE_BODY='...' gives the expression, over x and y of type PROBE_TYPE.

#include "../cuda/portable_configuration.hpp"
#include "../portable/portable.hpp"

#include <cuda/std/complex>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <type_traits>

using complex64 = ::cuda::std::complex<float>;
using complex128 = ::cuda::std::complex<double>;

// A value with a comma does not survive nvcc's command line, so a binary
// call is given as its function name alone.
#ifdef PROBE_BINARY
#define PROBE_BODY PROBE_BINARY(x, y)
#endif

REXLIB_PORTABLE_FUNCTION inline auto probe(PROBE_TYPE x, PROBE_TYPE y)
	-> typename std::decay<decltype(PROBE_BODY)>::type
{
	(void)y;
	return PROBE_BODY;
}

REXLIB_KERNEL_ENTRY void kernel(const PROBE_TYPE *x, void *result)
{
	*static_cast<decltype(probe(x[0], x[1]))*>(result) = probe(x[0], x[1]);
}
