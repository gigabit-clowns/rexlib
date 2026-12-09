// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <dispatch/memory_reach.hpp>
#include <hardware/device_memory_resource.hpp>
#include <hardware/pinned_memory_resource.hpp>

#include "../hardware/caching_allocator/mock/mock_memory_resource.hpp"

using namespace rexlib;

TEST_CASE(
	"reach_memory should reach the memory of its own device directly",
	"[memory_reach]"
)
{
	const cuda::device_memory_resource own(1);
	const cuda::device_memory_resource other(0);

	CHECK( cuda::reach_memory(&own, 1) == cuda::memory_reach::direct );
	CHECK( cuda::reach_memory(&other, 1) == cuda::memory_reach::unreachable );
}

TEST_CASE(
	"reach_memory should reach the page locked memory as its kind says",
	"[memory_reach]"
)
{
	const auto &pinned = cuda::pinned_memory_resource::get();

	CHECK(
		cuda::reach_memory(&pinned, 0) ==
		cuda::reach_pinned_memory(pinned.get_kind())
	);
}

TEST_CASE(
	"reach_pinned_memory should follow how the devices reach it",
	"[memory_reach]"
)
{
	CHECK(
		cuda::reach_pinned_memory(memory_resource_kind::unified) ==
		cuda::memory_reach::direct
	);
	CHECK(
		cuda::reach_pinned_memory(memory_resource_kind::device_mapped) ==
		cuda::memory_reach::over_bus
	);
	CHECK(
		cuda::reach_pinned_memory(memory_resource_kind::host_staging) ==
		cuda::memory_reach::host_only
	);
}

TEST_CASE(
	"reach_memory should leave the host memory of other resources to the host",
	"[memory_reach]"
)
{
	cuda::mock_memory_resource resource;

	SECTION( "host memory" )
	{
		REQUIRE_CALL(resource, get_kind())
			.RETURN(memory_resource_kind::host);

		CHECK( cuda::reach_memory(&resource, 0) == cuda::memory_reach::host_only );
	}

	SECTION( "memory that only claims to be reachable from a device" )
	{
		// Only this backend's resources are reached by its devices, whatever
		// another one says of its memory.
		REQUIRE_CALL(resource, get_kind())
			.RETURN(memory_resource_kind::unified);

		CHECK( cuda::reach_memory(&resource, 0) == cuda::memory_reach::host_only );
	}

	SECTION( "device memory of another backend" )
	{
		REQUIRE_CALL(resource, get_kind())
			.RETURN(memory_resource_kind::device_local);

		CHECK(
			cuda::reach_memory(&resource, 0) == cuda::memory_reach::unreachable
		);
	}
}

TEST_CASE(
	"reach_memory should not reach an operand without memory",
	"[memory_reach]"
)
{
	CHECK( cuda::reach_memory(nullptr, 0) == cuda::memory_reach::unreachable );
}

TEST_CASE(
	"is_host_only should tell the memory that only the host reaches",
	"[memory_reach]"
)
{
	const cuda::device_memory_resource device(0);
	const auto &pinned = cuda::pinned_memory_resource::get();
	cuda::mock_memory_resource host;
	cuda::mock_memory_resource foreign_device;
	ALLOW_CALL(host, get_kind())
		.RETURN(memory_resource_kind::host);
	ALLOW_CALL(foreign_device, get_kind())
		.RETURN(memory_resource_kind::device_local);

	CHECK( cuda::is_host_only(&host) );
	CHECK_FALSE( cuda::is_host_only(&device) );
	CHECK_FALSE( cuda::is_host_only(&foreign_device) );
	CHECK_FALSE( cuda::is_host_only(nullptr) );
	CHECK(
		cuda::is_host_only(&pinned) ==
		(cuda::reach_pinned_memory(pinned.get_kind()) ==
			cuda::memory_reach::host_only)
	);
}
