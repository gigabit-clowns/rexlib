// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <hardware/launch_context.hpp>

#include <hardware/device_profile.hpp>

#include <memory>
#include <stdexcept>

using namespace rexlib;

TEST_CASE(
	"a launch_context should return what it was built with",
	"[launch_context]"
)
{
	const auto profile = std::make_shared<const cuda::device_profile>(4, 8);
	const cudaStream_t stream = cudaStreamPerThread;

	const cuda::launch_context context(stream, profile);

	CHECK( context.get_stream() == stream );
	CHECK( &context.get_profile() == profile.get() );
}

TEST_CASE(
	"a launch_context should refuse to be built without a device profile",
	"[launch_context]"
)
{
	CHECK_THROWS_AS(
		cuda::launch_context(nullptr, nullptr),
		std::invalid_argument
	);
}
