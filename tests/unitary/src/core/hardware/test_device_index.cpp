// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/hardware/device_index.hpp>

#include <sstream>


using namespace rexlib;

TEST_CASE(
	"construct device_index should produce the expected value",
	"[device_index]"
)
{
	device_index index("example-backend", 4);
	CHECK( index.get_backend_name() == "example-backend" );
	CHECK( index.get_device_id() == 4 );
}

TEST_CASE(
	"parsing a valid device_index string should produce the expected object",
	"[device_index]"
)
{
	device_index index;

	CHECK( parse_device_index("cuda:3", index) );
	CHECK( index.get_backend_name() == "cuda" );
	CHECK( index.get_device_id() == 3 );

	CHECK( parse_device_index("cuda", index) );
	CHECK( index.get_backend_name() == "cuda" );
	CHECK( index.get_device_id() == 0 );
}

TEST_CASE(
	"parsing invalid device_index should return false",
	"[device_index]"
)
{
	device_index index;
	CHECK_FALSE( parse_device_index("3:example", index) );
	CHECK_FALSE( parse_device_index(":3", index) );
	CHECK_FALSE( parse_device_index("test:", index) );
	CHECK_FALSE( parse_device_index(":", index) );
	CHECK_FALSE( parse_device_index("", index) );
}

TEST_CASE(
	"outputting device_index to ostream should produce the expected string",
	"[device_index]"
)
{
	std::ostringstream oss;
	const device_index index("example", 4);
	oss << index;
	CHECK( oss.str() == "example:4" );
}
