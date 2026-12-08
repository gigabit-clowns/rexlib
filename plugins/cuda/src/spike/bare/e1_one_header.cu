// SPDX-License-Identifier: GPL-3.0-only

// A0 spike, E1. One header for host and device: the portable functors run
// in a kernel, on the host from the same header, and against the CPU
// backend's own helpers.

#include "../portable/functors.hpp"
#include "device_run.hpp"

#include <numerical/arithmetic.hpp>
#include <numerical/floor_division.hpp>
#include <numerical/rounding.hpp>

#include <cstdint>
#include <limits>

namespace
{

template <typename Functor, typename T>
REXLIB_KERNEL_ENTRY void binary_kernel(
	std::size_t count, T *result, const T *x, const T *y
)
{
	const std::size_t i =
		blockIdx.x * static_cast<std::size_t>(blockDim.x) + threadIdx.x;
	if (i < count)
	{
		result[i] = Functor()(x[i], y[i]);
	}
}

template <typename Functor, typename T>
REXLIB_KERNEL_ENTRY void unary_kernel(std::size_t count, T *result, const T *x)
{
	const std::size_t i =
		blockIdx.x * static_cast<std::size_t>(blockDim.x) + threadIdx.x;
	if (i < count)
	{
		result[i] = Functor()(x[i]);
	}
}

template <typename Functor, typename T>
std::vector<T> run_binary(const std::vector<T> &x, const std::vector<T> &y)
{
	const spike::device_array<T> device_x(x);
	const spike::device_array<T> device_y(y);
	const spike::device_array<T> device_result(x.size());
	binary_kernel<Functor, T><<<spike::block_count(x.size()), 256>>>(
		x.size(), device_result.get(), device_x.get(), device_y.get()
	);
	SPIKE_CHECK(cudaGetLastError());
	SPIKE_CHECK(cudaDeviceSynchronize());
	return device_result.download();
}

template <typename Functor, typename T>
std::vector<T> run_unary(const std::vector<T> &x)
{
	const spike::device_array<T> device_x(x);
	const spike::device_array<T> device_result(x.size());
	unary_kernel<Functor, T><<<spike::block_count(x.size()), 256>>>(
		x.size(), device_result.get(), device_x.get()
	);
	SPIKE_CHECK(cudaGetLastError());
	SPIKE_CHECK(cudaDeviceSynchronize());
	return device_result.download();
}

template <typename T>
std::vector<T> make_integers()
{
	std::vector<T> result;
	for (int value = -40; value <= 40; ++value)
	{
		result.push_back(static_cast<T>(value * 37 + 5));
	}
	result.push_back(std::numeric_limits<T>::max());
	result.push_back(std::numeric_limits<T>::min() + 1);
	return result;
}

template <typename T>
std::vector<T> make_reals()
{
	std::vector<T> result;
	for (int value = -64; value <= 64; ++value)
	{
		result.push_back(static_cast<T>(value) / T(4));
		result.push_back(static_cast<T>(value) * T(1.37));
	}
	result.push_back(std::numeric_limits<T>::infinity());
	result.push_back(-std::numeric_limits<T>::infinity());
	result.push_back(std::numeric_limits<T>::quiet_NaN());
	result.push_back(std::numeric_limits<T>::max());
	result.push_back(std::numeric_limits<T>::denorm_min());
	result.push_back(T(-0.0));
	return result;
}

// Every pair of the values, the second never zero for integers.
template <typename T>
void make_pairs(
	const std::vector<T> &values, bool skip_zero,
	std::vector<T> &x, std::vector<T> &y
)
{
	for (const T left : values)
	{
		for (const T right : values)
		{
			if (skip_zero && right == T(0))
			{
				continue;
			}
			x.push_back(left);
			y.push_back(right);
		}
	}
}

template <typename T>
int check_type(const char *name, bool integral, bool plant)
{
	using namespace rexlib;
	int failures = 0;
	char label[96];

	std::vector<T> x;
	std::vector<T> y;
	make_pairs(integral ? make_integers<T>() : make_reals<T>(), integral, x, y);

	auto device = run_binary<portable::add_functor, T>(x, y);
	std::vector<T> host(x.size());
	std::vector<T> reference(x.size());
	for (std::size_t i = 0; i < x.size(); ++i)
	{
		host[i] = portable::add_functor()(x[i], y[i]);
		reference[i] = cpu::sum_of(x[i], y[i]);
	}
	if (plant)
	{
		std::memset(&device[device.size() / 2], 0x5A, sizeof(T));
	}
	std::snprintf(label, sizeof(label), "add %s: device against host", name);
	failures += spike::report(
		label, spike::count_bit_differences(device, host), x.size()
	);
	std::snprintf(label, sizeof(label), "add %s: device against CPU", name);
	failures += spike::report(
		label, spike::count_bit_differences(device, reference), x.size()
	);

	device = run_binary<portable::floor_divide_functor, T>(x, y);
	for (std::size_t i = 0; i < x.size(); ++i)
	{
		host[i] = portable::floor_divide_functor()(x[i], y[i]);
		reference[i] = cpu::floor_div(x[i], y[i]);
	}
	std::snprintf(
		label, sizeof(label), "floor_div %s: device against host", name
	);
	failures += spike::report(
		label, spike::count_bit_differences(device, host), x.size()
	);
	std::snprintf(
		label, sizeof(label), "floor_div %s: device against CPU", name
	);
	failures += spike::report(
		label, spike::count_bit_differences(device, reference), x.size()
	);
	return failures;
}

template <typename T>
int check_rounding(const char *name)
{
	using namespace rexlib;
	char label[96];
	const auto x = make_reals<T>();
	const auto device = run_unary<portable::round_functor, T>(x);
	std::vector<T> reference(x.size());
	for (std::size_t i = 0; i < x.size(); ++i)
	{
		reference[i] = cpu::round_half_to_even(x[i]);
	}
	std::snprintf(label, sizeof(label), "round %s: device against CPU", name);
	return spike::report(
		label, spike::count_bit_differences(device, reference), x.size()
	);
}

} // namespace

int main(int argc, char **argv)
{
	const bool plant = argc > 1 && std::strcmp(argv[1], "--plant") == 0;
	int failures = 0;
	failures += check_type<std::int32_t>("int32", true, plant);
	failures += check_type<std::int8_t>("int8", true, false);
	failures += check_type<std::uint16_t>("uint16", true, false);
	failures += check_type<std::int64_t>("int64", true, false);
	failures += check_type<float>("float32", false, false);
	failures += check_type<double>("float64", false, false);
	failures += check_rounding<float>("float32");
	failures += check_rounding<double>("float64");
	std::printf("failures: %d\n", failures);
	return failures == 0 ? 0 : 1;
}
