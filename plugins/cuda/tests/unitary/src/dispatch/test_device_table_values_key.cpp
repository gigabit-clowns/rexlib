// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <dispatch/device_table_values_key.hpp>

#include <cstdint>
#include <vector>

using namespace rexlib;

namespace
{

cuda::device_table_values_key make_key(
	int ordinal,
	const std::vector<std::int64_t> &values
)
{
	return cuda::device_table_values_key(
		ordinal,
		values.data(),
		values.size() * sizeof(std::int64_t)
	);
}

} // anonymous namespace

TEST_CASE(
	"a device_table_values_key should name the device and the values",
	"[device_table_values_key]"
)
{
	const std::vector<std::int64_t> values = { 0, 48, 96, -16 };
	const auto key = make_key(0, values);
	const auto same = make_key(0, std::vector<std::int64_t>(values));

	CHECK( key.equals(same) );
	CHECK( key.hash() == same.hash() );
	CHECK( !key.equals(make_key(1, values)) );
	CHECK( !key.equals(make_key(0, { 0, 48, 96, -8 })) );
	CHECK( !key.equals(make_key(0, { 0, 48, 96 })) );
	CHECK( !key.equals(make_key(0, { 0, 48, 96, -16, 0 })) );
}

TEST_CASE(
	"a device_table_values_key should take no values with a null pointer",
	"[device_table_values_key]"
)
{
	const cuda::device_table_values_key key(0, nullptr, 0);
	const auto same = make_key(0, {});

	CHECK( key.equals(same) );
	CHECK( key.hash() == same.hash() );
	CHECK( !key.equals(make_key(0, { 0 })) );
}
