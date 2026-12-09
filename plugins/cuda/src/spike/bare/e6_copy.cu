// SPDX-License-Identifier: GPL-3.0-only

// A0 spike, E6. A few entries of the converting copy table against the
// CPU's cast, through the linear path and through the strided walk.

#include "../cuda/portable_configuration.hpp"
#include "../copy_launch_table.cu"
#include "device_run.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <numerical/load_store.hpp>

#include <complex>

namespace
{

using namespace rexlib;
using namespace rexlib::cuda::spike;

// std::vector<bool> has no data(): a boolean result is held as bytes.
template <typename T>
struct held { using type = T; };

template <>
struct held<bool> { using type = unsigned char; };

template <typename To, typename From>
int check(
	const char *name, numerical_type to, numerical_type from,
	const std::vector<From> &source, bool strided
)
{
	// The strided case reads a 2 by n/2 source backwards along both axes.
	const std::size_t count = source.size();
	launch_geometry geometry{};
	geometry.count = count;
	geometry.linear = !strided;
	geometry.steps = linear_steps{{ 1, 1, 0, 0 }};
	geometry.layout.rank = 2;
	geometry.layout.extents[0] = 2;
	geometry.layout.extents[1] = static_cast<std::int64_t>(count / 2);
	geometry.layout.strides[0][0] = static_cast<std::int64_t>(count / 2);
	geometry.layout.strides[0][1] = 1;
	geometry.layout.strides[1][0] = -static_cast<std::int64_t>(count / 2);
	geometry.layout.strides[1][1] = -1;

	const ::spike::device_array<From> device_source(source);
	const ::spike::device_array<typename held<To>::type> device_result(count);
	const void *inputs[1] = {
		strided ? device_source.get() + (count - 1) : device_source.get()
	};
	const auto launcher = copy_launch_table
		[static_cast<std::size_t>(to)][static_cast<std::size_t>(from)];
	if (launcher == nullptr)
	{
		std::printf("%-44s NO ENTRY\n", name);
		return 1;
	}
	launcher(nullptr, geometry, device_result.get(), inputs);
	SPIKE_CHECK(cudaDeviceSynchronize());
	auto device = device_result.download();
	if (std::getenv("SPIKE_PLANT") != nullptr)
	{
		std::memset(static_cast<void*>(&device[count / 3]), 0x5A, sizeof(To));
	}

	std::vector<typename held<To>::type> reference(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		const std::size_t j = strided ? count - 1 - i : i;
		To value;
		cpu::cast(&value, &source[j]);
		reference[i] = value;
	}
	std::size_t different = 0;
	for (std::size_t i = 0; i < count; ++i)
	{
		different += std::memcmp(
			static_cast<const void*>(&device[i]),
			static_cast<const void*>(&reference[i]), sizeof(To)
		) != 0;
	}
	std::printf(
		"%-44s %s (%zu of %zu differ)\n", name,
		different == 0 ? "equal" : "DIFFERENT", different, count
	);
	return different == 0 ? 0 : 1;
}

template <typename T>
std::vector<T> ramp(double scale)
{
	std::vector<T> result;
	for (int i = -500; i < 500; ++i)
	{
		result.push_back(static_cast<T>(i * scale));
	}
	return result;
}

} // namespace

int main()
{
	int failures = 0;
	std::vector<std::complex<double>> complex_source;
	std::vector<float16_t> half_source;
	for (int i = -500; i < 500; ++i)
	{
		complex_source.emplace_back(i * 0.37, -i * 1.5);
		half_source.emplace_back(static_cast<float>(i) * 0.25F);
	}
	using c64 = std::complex<float>;
	using c16 = std::complex<float16_t>;
	for (const bool strided : { false, true })
	{
		std::printf(strided ? "strided walk:\n" : "linear:\n");
		failures += check<float16_t, double>(
			"float16 from float64", numerical_type::float16,
			numerical_type::float64, ramp<double>(0.3331), strided
		);
		failures += check<c64, std::int32_t>(
			"complex_float32 from int32", numerical_type::complex_float32,
			numerical_type::int32, ramp<std::int32_t>(1234567.0), strided
		);
		failures += check<bool, float>(
			"boolean from float32", numerical_type::boolean,
			numerical_type::float32, ramp<float>(0.5), strided
		);
		failures += check<std::int8_t, float16_t>(
			"int8 from float16", numerical_type::int8,
			numerical_type::float16, half_source, strided
		);
		failures += check<c16, std::complex<double>>(
			"complex_float16 from complex_float64",
			numerical_type::complex_float16,
			numerical_type::complex_float64, complex_source, strided
		);
		failures += check<float, std::uint64_t>(
			"float32 from uint64", numerical_type::float32,
			numerical_type::uint64, ramp<std::uint64_t>(1e15), strided
		);
		failures += check<double, double>(
			"float64 from float64 (erased)", numerical_type::float64,
			numerical_type::float64, ramp<double>(0.1), strided
		);
	}
	std::printf("failures: %d\n", failures);
	return failures;
}
