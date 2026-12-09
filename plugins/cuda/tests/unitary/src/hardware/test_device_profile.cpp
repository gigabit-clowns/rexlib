// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <hardware/device_profile.hpp>

#include "test_driver.hpp"

#include <cuda_runtime.h>

using namespace rexlib;

TEST_CASE(
	"a device_profile should return what it was built with",
	"[device_profile]"
)
{
	const cuda::device_profile profile(16, 2147483647U);

	CHECK( profile.get_multiprocessor_count() == 16 );
	CHECK( profile.get_max_grid_size() == 2147483647U );
}

TEST_CASE(
	"a device_profile should describe a device as the driver does",
	"[device_profile]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	cudaDeviceProp properties;
	REQUIRE( cudaGetDeviceProperties(&properties, 0) == cudaSuccess );

	const auto profile = cuda::device_profile::query(0);

	CHECK(
		profile.get_multiprocessor_count() ==
		static_cast<unsigned>(properties.multiProcessorCount)
	);
	CHECK(
		profile.get_max_grid_size() ==
		static_cast<unsigned>(properties.maxGridSize[0])
	);
}
