// SPDX-License-Identifier: GPL-3.0-only

// A0 spike, E4. A Boost.Math constant inside a kernel: the functor of
// radians as the CPU writes it, and the double constant of pi.

#include "../cuda/portable_configuration.hpp"
#include "../portable/portable.hpp"
#include "device_run.hpp"

#include <boost/math/constants/constants.hpp>

namespace
{

struct radians_functor
{
	template <typename T>
	REXLIB_PORTABLE_FUNCTION T operator()(T value) const noexcept
	{
		return value * boost::math::constants::degree<T>();
	}
};

struct pi_functor
{
	REXLIB_PORTABLE_FUNCTION double operator()(double value) const noexcept
	{
		return value * boost::math::double_constants::pi;
	}
};

template <typename Functor, typename T>
REXLIB_KERNEL_ENTRY void kernel(std::size_t count, T *result, const T *x)
{
	const std::size_t i =
		blockIdx.x * static_cast<std::size_t>(blockDim.x) + threadIdx.x;
	if (i < count)
	{
		result[i] = Functor()(x[i]);
	}
}

template <typename Functor, typename T>
int run(const char *name)
{
	std::vector<T> x;
	for (int i = -2000; i <= 2000; ++i)
	{
		x.push_back(static_cast<T>(i) * T(0.37));
	}
	const spike::device_array<T> input(x);
	const spike::device_array<T> output(x.size());
	kernel<Functor, T><<<spike::block_count(x.size()), 256>>>(
		x.size(), output.get(), input.get()
	);
	SPIKE_CHECK(cudaGetLastError());
	const auto device = output.download();
	std::vector<T> host(x.size());
	for (std::size_t i = 0; i < x.size(); ++i)
	{
		host[i] = Functor()(x[i]);
	}
	return spike::report(
		name, spike::count_bit_differences(device, host), x.size()
	);
}

} // namespace

int main()
{
	int failures = 0;
	failures += run<radians_functor, float>("radians float32");
	failures += run<radians_functor, double>("radians float64");
	failures += run<pi_functor, double>("pi float64");
	return failures;
}
