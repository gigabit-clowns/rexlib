// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <rexlib/backends/portable/em/programs/projection/stored_voxel.hpp> // editorconfig-checker-disable-line

#include <cstdint>

using namespace rexlib::portable;

namespace
{

std::int32_t wrapped(std::int32_t g, std::int32_t extent)
{
	return ((g % extent) + extent) % extent;
}

} // anonymous namespace

TEST_CASE(
	"find_stored_voxel should give the voxels with g_x >= 0 as they are, "
	"wrapped along y and z",
	"[stored_voxel]"
)
{
	const auto voxel = find_stored_voxel(7, 2, -3, 1);

	CHECK( voxel.present );
	CHECK_FALSE( voxel.conjugated );
	CHECK( voxel.x == 2 );
	CHECK( voxel.y == 4 );
	CHECK( voxel.z == 1 );
}

TEST_CASE(
	"find_stored_voxel should give a voxel with g_x < 0 as the conjugate "
	"of the voxel at -g",
	"[stored_voxel]"
)
{
	const auto voxel = find_stored_voxel(7, -2, -3, 1);

	CHECK( voxel.present );
	CHECK( voxel.conjugated );
	CHECK( voxel.x == 2 );
	CHECK( voxel.y == 3 );
	CHECK( voxel.z == 6 );
}

TEST_CASE(
	"find_stored_voxel should give the voxel g_x = -N / 2 of an even N as "
	"the stored plane N / 2, not conjugated",
	"[stored_voxel]"
)
{
	const auto voxel = find_stored_voxel(8, -4, -3, 4);

	CHECK( voxel.present );
	CHECK_FALSE( voxel.conjugated );
	CHECK( voxel.x == 4 );
	CHECK( voxel.y == 5 );
	CHECK( voxel.z == 4 );
}

TEST_CASE(
	"find_stored_voxel should hold no voxel beyond N / 2 along any axis",
	"[stored_voxel]"
)
{
	CHECK_FALSE( find_stored_voxel(8, 5, 0, 0).present );
	CHECK_FALSE( find_stored_voxel(8, -5, 0, 0).present );
	CHECK_FALSE( find_stored_voxel(8, 0, 5, 0).present );
	CHECK_FALSE( find_stored_voxel(8, 0, 0, -5).present );
	CHECK_FALSE( find_stored_voxel(7, -4, 0, 0).present );
	CHECK_FALSE( find_stored_voxel(7, 0, 4, 0).present );
	CHECK( find_stored_voxel(7, -3, 3, -3).present );
}

TEST_CASE(
	"find_stored_voxel should give every voxel within N / 2 an element of "
	"the half spectrum at g or at -g",
	"[stored_voxel]"
)
{
	const auto extent = GENERATE(as<std::int32_t>(), 1, 2, 3, 4, 5, 8, 9);
	const auto half = extent / 2;

	for (auto g_z = -half; g_z <= half; ++g_z)
	{
		for (auto g_y = -half; g_y <= half; ++g_y)
		{
			for (auto g_x = -half; g_x <= half; ++g_x)
			{
				INFO(
					"N " << extent << " g " << g_x << " " << g_y << " " << g_z
				);
				const auto voxel = find_stored_voxel(extent, g_x, g_y, g_z);
				const auto sign = voxel.conjugated ? -1 : 1;
				REQUIRE( voxel.present );
				CHECK( voxel.x >= 0 );
				CHECK( voxel.x <= half );
				CHECK(
					wrapped(voxel.x, extent) ==
					wrapped(sign * g_x, extent)
				);
				CHECK( voxel.y == wrapped(sign * g_y, extent) );
				CHECK( voxel.z == wrapped(sign * g_z, extent) );
				const auto folded = extent % 2 == 0 && g_x == -half;
				CHECK( voxel.conjugated == (g_x < 0 && !folded) );
			}
		}
	}
}

TEST_CASE(
	"find_voxel_aliases should give every voxel that find_stored_voxel "
	"stores unconjugated at an element, and no other",
	"[stored_voxel]"
)
{
	const auto extent = GENERATE(range(1, 10));
	const auto half = extent / 2;

	for (std::int32_t x = 0; x <= half; ++x)
	{
		for (std::int32_t y = 0; y < extent; ++y)
		{
			for (std::int32_t z = 0; z < extent; ++z)
			{
				const auto aliases = find_voxel_aliases(extent, x, y, z);
				std::int32_t listed = 0;
				for (std::int32_t i = 0; i < aliases.x_count; ++i)
				{
					for (std::int32_t j = 0; j < aliases.y_count; ++j)
					{
						for (std::int32_t k = 0; k < aliases.z_count; ++k)
						{
							const auto voxel = find_stored_voxel(
								extent,
								aliases.x[i],
								aliases.y[j],
								aliases.z[k]
							);
							CHECK( voxel.present );
							CHECK_FALSE( voxel.conjugated );
							CHECK( voxel.x == x );
							CHECK( voxel.y == y );
							CHECK( voxel.z == z );
							++listed;
						}
					}
				}

				std::int32_t stored = 0;
				for (auto g_x = -half; g_x <= half; ++g_x)
				{
					for (auto g_y = -half; g_y <= half; ++g_y)
					{
						for (auto g_z = -half; g_z <= half; ++g_z)
						{
							const auto voxel =
								find_stored_voxel(extent, g_x, g_y, g_z);
							if (
								voxel.present && !voxel.conjugated &&
								voxel.x == x && voxel.y == y && voxel.z == z
							)
							{
								++stored;
							}
						}
					}
				}
				CHECK( listed == stored );
			}
		}
	}
}
