// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/fourier/fourier_transform_geometry.hpp>

#include <array>
#include <cstdint>

using namespace rexlib;
using cuda::fourier_side_geometry;
using cuda::fourier_transform_geometry;
using cuda::fourier_transform_kind;

namespace
{

using embed_type = std::array<std::int64_t, 3>;

fourier_transform_geometry make_geometry(
	std::int64_t batch = 3,
	std::int64_t output_stride = 1,
	fourier_transform_kind kind = fourier_transform_kind::complex_to_complex
)
{
	const fourier_side_geometry input(embed_type{{ 4, 6, 1 }}, 1, 24);
	const fourier_side_geometry output(
		embed_type{{ 4, 6, 1 }},
		output_stride,
		24
	);
	return fourier_transform_geometry(
		kind,
		2,
		embed_type{{ 4, 6, 1 }},
		batch,
		input,
		output
	);
}

} // anonymous namespace

TEST_CASE(
	"a fourier_transform_geometry should hold what it describes",
	"[fourier_transform_geometry]"
)
{
	const auto geometry = make_geometry();

	CHECK( geometry.get_kind() == fourier_transform_kind::complex_to_complex );
	CHECK( geometry.get_rank() == 2 );
	CHECK( geometry.get_extents() == embed_type{{ 4, 6, 1 }} );
	CHECK( geometry.get_batch() == 3 );
	CHECK( geometry.get_input().get_embed() == embed_type{{ 4, 6, 1 }} );
	CHECK( geometry.get_input().get_stride() == 1 );
	CHECK( geometry.get_input().get_distance() == 24 );
}

TEST_CASE(
	"fourier_transform_geometry should compare and hash equal geometries "
	"alike",
	"[fourier_transform_geometry]"
)
{
	const auto geometry = make_geometry();

	CHECK( geometry == make_geometry() );
	CHECK( geometry.hash() == make_geometry().hash() );
	CHECK( geometry != make_geometry(4) );
	CHECK( geometry != make_geometry(3, 2) );
	CHECK(
		geometry !=
			make_geometry(3, 1, fourier_transform_kind::complex_to_real)
	);
	CHECK( geometry.get_input() != make_geometry(3, 2).get_output() );
}
