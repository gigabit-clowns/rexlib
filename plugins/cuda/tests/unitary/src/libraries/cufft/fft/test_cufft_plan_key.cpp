// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <libraries/cufft/fft/cufft_plan_key.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <cstdint>

using namespace rexlib;
using cuda::cufft_plan_key;
using cuda::fourier_side_geometry;
using cuda::fourier_transform_geometry;
using cuda::fourier_transform_kind;

namespace
{

using embed_type = std::array<std::int64_t, 3>;

fourier_transform_geometry make_geometry(
	std::int64_t batch,
	fourier_transform_kind kind = fourier_transform_kind::complex_to_complex
)
{
	const fourier_side_geometry side(embed_type{{ 8, 1, 1 }}, 1, 8);
	return fourier_transform_geometry(
		kind,
		1,
		embed_type{{ 8, 1, 1 }},
		batch,
		side,
		side
	);
}

} // anonymous namespace

TEST_CASE(
	"a cufft_plan_key should name the device, the element type and the "
	"geometry",
	"[cufft_plan_key]"
)
{
	const cufft_plan_key key(
		0,
		numerical_type::complex_float32,
		make_geometry(2)
	);
	const cufft_plan_key same(
		0,
		numerical_type::complex_float32,
		make_geometry(2)
	);

	CHECK( key.equals(same) );
	CHECK( key.hash() == same.hash() );
	CHECK_FALSE(
		key.equals(
			cufft_plan_key(1, numerical_type::complex_float32, make_geometry(2))
		)
	);
	CHECK_FALSE(
		key.equals(
			cufft_plan_key(0, numerical_type::complex_float64, make_geometry(2))
		)
	);
	CHECK_FALSE(
		key.equals(
			cufft_plan_key(
				0,
				numerical_type::complex_float32,
				make_geometry(2, fourier_transform_kind::real_to_complex)
			)
		)
	);
	CHECK_FALSE(
		key.equals(
			cufft_plan_key(0, numerical_type::complex_float32, make_geometry(3))
		)
	);
}
