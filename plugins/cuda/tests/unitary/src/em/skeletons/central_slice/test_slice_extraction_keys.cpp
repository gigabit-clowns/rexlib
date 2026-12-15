// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <em/skeletons/central_slice/slice_extraction_keys.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>

using namespace rexlib;

TEST_CASE(
	"a kaiser_bessel_table_key should name the device, the window and the "
	"type",
	"[slice_extraction_keys]"
)
{
	const auto single = numerical_type::float32;
	const cuda::kaiser_bessel_table_key key(0, 2.0, 9.0, single);
	const cuda::kaiser_bessel_table_key same(0, 2.0, 9.0, single);

	CHECK( key.equals(same) );
	CHECK( key.hash() == same.hash() );
	CHECK( !key.equals(cuda::kaiser_bessel_table_key(1, 2.0, 9.0, single)) );
	CHECK( !key.equals(cuda::kaiser_bessel_table_key(0, 2.5, 9.0, single)) );
	CHECK( !key.equals(cuda::kaiser_bessel_table_key(0, 2.0, 9.5, single)) );
	CHECK( !key.equals(
		cuda::kaiser_bessel_table_key(0, 2.0, 9.0, numerical_type::float64)
	) );
}

TEST_CASE(
	"a kaiser_bessel_table_key should hash a shape of -0 as one of 0",
	"[slice_extraction_keys]"
)
{
	const auto single = numerical_type::float32;
	const cuda::kaiser_bessel_table_key positive(0, 1.5, 0.0, single);
	const cuda::kaiser_bessel_table_key negative(0, 1.5, -0.0, single);

	CHECK( positive.equals(negative) );
	CHECK( positive.hash() == negative.hash() );
}

TEST_CASE(
	"a slice_volume_phases_key should name the device and the extent",
	"[slice_extraction_keys]"
)
{
	const cuda::slice_volume_phases_key key(0, 63);
	const cuda::slice_volume_phases_key same(0, 63);

	CHECK( key.equals(same) );
	CHECK( key.hash() == same.hash() );
	CHECK( !key.equals(cuda::slice_volume_phases_key(1, 63)) );
	CHECK( !key.equals(cuda::slice_volume_phases_key(0, 65)) );
}
