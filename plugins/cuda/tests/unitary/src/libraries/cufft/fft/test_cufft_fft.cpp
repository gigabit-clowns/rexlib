// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <libraries/cufft/fft/cufft_fft.hpp>
#include <libraries/cufft/fft/cufft_plan_key.hpp>

#include "../../../hardware/test_driver.hpp"

#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <complex>
#include <cstdint>

using namespace rexlib;
using cuda::cufft_fft;
using cuda::cufft_plan_key;
using cuda::fourier_side_geometry;
using cuda::fourier_transform_geometry;
using cuda::fourier_transform_kind;

namespace
{

using embed_type = std::array<std::int64_t, 3>;

fourier_transform_geometry make_geometry()
{
	const fourier_side_geometry side(embed_type{{ 16, 16, 1 }}, 1, 256);
	return fourier_transform_geometry(
		fourier_transform_kind::complex_to_complex,
		2,
		embed_type{{ 16, 16, 1 }},
		4,
		side,
		side
	);
}

} // anonymous namespace

TEST_CASE(
	"cufft_fft should support single and double precision, real and complex",
	"[cufft_fft]"
)
{
	CHECK( cufft_fft::supports<float32_t>::value );
	CHECK( cufft_fft::supports<float64_t>::value );
	CHECK( cufft_fft::supports<std::complex<float32_t>>::value );
	CHECK( cufft_fft::supports<std::complex<float64_t>>::value );
	CHECK_FALSE( cufft_fft::supports<float16_t>::value );
	CHECK_FALSE( cufft_fft::supports<std::complex<float16_t>>::value );
	CHECK_FALSE( cufft_fft::supports<std::int32_t>::value );
}

TEST_CASE(
	"a cufft_fft should keep its plan in the cache, under a key naming its "
	"device",
	"[cufft_fft]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	program_cache cache(4);
	const cufft_plan_key key(0, numerical_type::complex_float32, make_geometry());
	const cufft_plan_key other_device(
		1,
		numerical_type::complex_float32,
		make_geometry()
	);
	REQUIRE( cache.touch(key) == nullptr );

	const cufft_fft first(
		make_geometry(),
		numerical_type::complex_float32,
		0,
		&cache
	);
	const auto stored = cache.touch(key);
	REQUIRE( stored != nullptr );
	CHECK( cache.touch(other_device) == nullptr );

	const cufft_fft second(
		make_geometry(),
		numerical_type::complex_float32,
		0,
		&cache
	);
	CHECK( cache.touch(key) == stored );
	CHECK( second.get_work_size() == first.get_work_size() );
}

TEST_CASE(
	"a cufft_fft should plan without a cache",
	"[cufft_fft]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	CHECK_NOTHROW(
		cufft_fft(
			make_geometry(),
			numerical_type::complex_float64,
			0,
			nullptr
		)
	);
}
