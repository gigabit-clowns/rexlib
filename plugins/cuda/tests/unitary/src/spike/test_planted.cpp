// SPDX-License-Identifier: GPL-3.0-only

// A0 spike, E7. Hidden cases that run the planted bugs; a tool that sees
// one fails the case, or the run.

#include <spike/planted.hpp>

#include "../hardware/test_driver.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cuda_runtime.h>

using namespace rexlib::cuda;

TEST_CASE( "spike planted host overflow", "[.planted-host]" )
{
	REQUIRE( spike::planted_host_overflow(16) == 7 );
}

TEST_CASE( "spike planted device overflow", "[.planted-device]" )
{
	if (!has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	void *result = nullptr;
	REQUIRE( cudaMalloc(&result, 256 * sizeof(int)) == cudaSuccess );
	spike::planted_device_overflow(nullptr, 256, static_cast<int*>(result));
	REQUIRE( cudaDeviceSynchronize() == cudaSuccess );
	REQUIRE( cudaFree(result) == cudaSuccess );
}
