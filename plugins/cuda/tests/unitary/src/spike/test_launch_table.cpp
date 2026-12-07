// SPDX-License-Identifier: GPL-3.0-only

// A0 spike, E5. The launch tables that device translation units define,
// reached from host code through the shared header.

#include <spike/launch_table.hpp>
#include <spike/portable/functors.hpp>

#include "../hardware/test_driver.hpp"

#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <catch2/catch_test_macros.hpp>

#include <complex>
#include <cstdint>
#include <cstring>
#include <vector>

#include <cuda_runtime.h>

using namespace rexlib;
using namespace rexlib::cuda;

namespace
{

template <typename T>
std::vector<T> run(
	const spike::binary_launch_table &table,
	numerical_type type,
	const std::vector<T> &x,
	const std::vector<T> &y
)
{
	const std::size_t bytes = x.size() * sizeof(T);
	void *device_x = nullptr;
	void *device_y = nullptr;
	void *device_result = nullptr;
	REQUIRE( cudaMalloc(&device_x, bytes) == cudaSuccess );
	REQUIRE( cudaMalloc(&device_y, bytes) == cudaSuccess );
	REQUIRE( cudaMalloc(&device_result, bytes) == cudaSuccess );
	REQUIRE(
		cudaMemcpy(device_x, x.data(), bytes, cudaMemcpyHostToDevice) ==
		cudaSuccess
	);
	REQUIRE(
		cudaMemcpy(device_y, y.data(), bytes, cudaMemcpyHostToDevice) ==
		cudaSuccess
	);

	cudaStream_t stream = nullptr;
	REQUIRE( cudaStreamCreate(&stream) == cudaSuccess );
	REQUIRE(
		spike::launch_binary(
			table, type, stream, x.size(), device_result, device_x, device_y
		)
	);
	REQUIRE( cudaStreamSynchronize(stream) == cudaSuccess );

	std::vector<T> result(x.size());
	REQUIRE(
		cudaMemcpy(
			static_cast<void*>(result.data()), device_result, bytes,
			cudaMemcpyDeviceToHost
		) == cudaSuccess
	);
	cudaStreamDestroy(stream);
	cudaFree(device_x);
	cudaFree(device_y);
	cudaFree(device_result);
	return result;
}

} // namespace

TEST_CASE( "spike launch tables have an entry per supported type", "[spike]" )
{
	const auto count = static_cast<std::size_t>(numerical_type::count);
	for (std::size_t i = 0; i < count; ++i)
	{
		REQUIRE( spike::add_launch_table[i] != nullptr );
	}

	const auto at = [](numerical_type type)
	{
		return spike::floor_divide_launch_table[
			static_cast<std::size_t>(type)
		];
	};
	REQUIRE( at(numerical_type::boolean) == nullptr );
	REQUIRE( at(numerical_type::complex_float32) == nullptr );
	REQUIRE( at(numerical_type::int32) != nullptr );
}

TEST_CASE( "spike launch tables run on a device", "[spike]" )
{
	if (!has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	SECTION( "add over int32" )
	{
		const std::vector<std::int32_t> x = { 1, -7, 2000000000, 40 };
		const std::vector<std::int32_t> y = { 5, 3, 5, -41 };
		const auto result =
			run(spike::add_launch_table, numerical_type::int32, x, y);

		REQUIRE( result == std::vector<std::int32_t>{ 6, -4, 2000000005, -1 } );
	}

	SECTION( "floor_divide over int32" )
	{
		const std::vector<std::int32_t> x = { 7, -7, 7, -7 };
		const std::vector<std::int32_t> y = { 2, 2, -2, -2 };
		const auto result = run(
			spike::floor_divide_launch_table, numerical_type::int32, x, y
		);

		REQUIRE( result == std::vector<std::int32_t>{ 3, -4, -4, 3 } );
	}

	SECTION( "add over float16, stored as the library stores it" )
	{
		const std::vector<float16_t> x = { 1.5F, -0.25F, 1000.0F };
		const std::vector<float16_t> y = { 2.25F, 0.125F, 24.0F };
		const auto result =
			run(spike::add_launch_table, numerical_type::float16, x, y);

		REQUIRE( static_cast<float>(result[0]) == 3.75F );
		REQUIRE( static_cast<float>(result[1]) == -0.125F );
		REQUIRE( static_cast<float>(result[2]) == 1024.0F );
	}

	SECTION( "add over complex_float32, stored as std::complex" )
	{
		const std::vector<std::complex<float>> x = { { 1.0F, 2.0F } };
		const std::vector<std::complex<float>> y = { { 0.5F, -4.0F } };
		const auto result = run(
			spike::add_launch_table, numerical_type::complex_float32, x, y
		);

		REQUIRE( result[0] == std::complex<float>(1.5F, -2.0F) );
	}

	SECTION( "add over boolean" )
	{
		const std::vector<char> x = { 0, 1, 0, 1 };
		const std::vector<char> y = { 0, 0, 1, 1 };
		const auto result =
			run(spike::add_launch_table, numerical_type::boolean, x, y);

		REQUIRE( result == std::vector<char>{ 0, 1, 1, 1 } );
	}
}
