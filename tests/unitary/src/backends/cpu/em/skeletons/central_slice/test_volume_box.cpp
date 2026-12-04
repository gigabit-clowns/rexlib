// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/volume_box.hpp>

using namespace rexlib::cpu;

TEST_CASE(
	"volume_box should clip the taps of a sample along each axis to its "
	"frequencies",
	"[volume_box]"
)
{
	const volume_box box(
		16,
		frequency_interval(-8, -5),
		frequency_interval(2, 5),
		frequency_interval(0, 8)
	);

	const auto low = box.clip_x(-1, 2);
	CHECK( low.get_begin() == 1 );
	CHECK( low.get_end() == 2 );

	const auto high = box.clip_x(8, 2);
	CHECK( high.get_begin() == 0 );
	CHECK( high.get_end() == 1 );

	const auto y = box.clip_y(4, 3);
	CHECK( y.get_begin() == 0 );
	CHECK( y.get_end() == 2 );

	const auto z = box.clip_z(-9, 3);
	CHECK( z.get_begin() == 1 );
	CHECK( z.get_end() == 3 );
	CHECK( box.clip_z(-4, 2).is_empty() );
}

TEST_CASE(
	"volume_box should store a frequency below 0 at its sum with the extent",
	"[volume_box]"
)
{
	const volume_box box(
		16,
		frequency_interval(-8, -5),
		frequency_interval(2, 5),
		frequency_interval(0, 8)
	);

	CHECK( box.get_stored_z(-8) == 8 );
	CHECK( box.get_stored_z(-5) == 11 );
	CHECK( box.get_stored_y(2) == 2 );
	CHECK( box.get_stored_y(5) == 5 );
	CHECK( box.get_stored_x(0) == 0 );
	CHECK( box.get_stored_x(8) == 8 );
}

TEST_CASE(
	"volume_box should store the lowest frequency of an even extent along x "
	"where the highest is",
	"[volume_box]"
)
{
	const volume_box box(
		16,
		frequency_interval(0, 8),
		frequency_interval(0, 8),
		frequency_interval(-8, -8)
	);

	const auto taps = box.clip_x(-9, 3);
	CHECK( taps.get_begin() == 1 );
	CHECK( taps.get_end() == 2 );
	CHECK( box.clip_x(-7, 2).is_empty() );
	CHECK( box.get_stored_x(-8) == 8 );

	const auto reach = box.get_reach(1.5);
	CHECK( reach.get_lower(0) == -9.5 );
	CHECK( reach.get_upper(0) == -6.5 );
}

TEST_CASE(
	"volume_box should reach its frequencies widened by a margin",
	"[volume_box]"
)
{
	const volume_box box(
		16,
		frequency_interval(-8, -5),
		frequency_interval(2, 5),
		frequency_interval(0, 8)
	);

	const auto reach = box.get_reach(1.5);

	CHECK( reach.get_lower(0) == -1.5 );
	CHECK( reach.get_upper(0) == 9.5 );
	CHECK( reach.get_lower(1) == 0.5 );
	CHECK( reach.get_upper(1) == 6.5 );
	CHECK( reach.get_lower(2) == -9.5 );
	CHECK( reach.get_upper(2) == -3.5 );
}
