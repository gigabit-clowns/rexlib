// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "test_fixture.hpp"

#include <rexlib/core/exceptions/unsupported_capability_error.hpp>
#include <rexlib/core/hardware/command_token.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/access_hazard_tracker.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/array_wait.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/transfer.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

using namespace rexlib;

namespace
{

// Large enough that the fill is still running when it has been enqueued.
constexpr std::size_t element_count = std::size_t(1) << 26;

array make_filled_device_array(const execution_context &context)
{
	const std::vector<std::size_t> extents = { element_count };

	return full(
		make_contiguous_array_descriptor(
			make_span(extents),
			numerical_type::int32
		),
		memory_resource_affinity::device,
		scalar_value(7),
		context
	);
}

} // anonymous namespace

TEST_CASE(
	"wait should return once the commands that use a device array finished",
	"[cuda][wait]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	auto subject = make_filled_device_array(fixture.get_context());
	std::vector<command_token> tokens;
	subject.get_access_hazard_tracker()->collect(read_write, tokens);

	wait(const_array_ref(subject));

	for (const auto &token : tokens)
	{
		CHECK( token.is_complete() );
	}
}

TEST_CASE(
	"wait should serve device memory that get_host_data refuses",
	"[cuda][wait]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	auto subject = make_filled_device_array(fixture.get_context());

	CHECK_THROWS_AS(
		get_host_data(const_array_ref(subject)),
		unsupported_capability_error
	);
	CHECK_NOTHROW( wait(const_array_ref(subject)) );
}

TEST_CASE(
	"wait should leave an array readable with what the commands wrote",
	"[cuda][wait]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	auto subject = make_filled_device_array(fixture.get_context());
	wait(const_array_ref(subject));
	auto back = to_host(subject, fixture.get_context());

	const auto *data =
		static_cast<const std::int32_t*>(get_host_data(const_array_ref(back)));
	std::size_t wrong = 0;
	for (std::size_t i = 0; i < element_count; ++i)
	{
		wrong += data[i] != 7;
	}
	CHECK( wrong == 0 );
}
