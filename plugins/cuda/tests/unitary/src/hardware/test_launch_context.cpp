// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <hardware/launch_context.hpp>

#include <hardware/device_profile.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/content_stamp.hpp>
#include <rexlib/core/span.hpp>

#include <array>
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

TEST_CASE(
	"a launch_context should give no known contents for an input it was "
	"given no stamp of",
	"[launch_context]"
)
{
	const auto profile = std::make_shared<const cuda::device_profile>(4, 8);
	const std::array<content_stamp, 1> stamps = {};
	const cuda::launch_context with_one(
		cudaStreamPerThread,
		profile,
		make_span(stamps)
	);
	const cuda::launch_context with_none(cudaStreamPerThread, profile);

	// A stamp of no known contents never matches, itself included.
	for (const auto &stamp : {
		with_one.get_input_stamp(0),
		with_one.get_input_stamp(1),
		with_none.get_input_stamp(0)
	})
	{
		operand_descriptor descriptor;
		descriptor.set_content_stamp(stamp);
		CHECK_FALSE( descriptor.has_contents_of(descriptor) );
	}
}
