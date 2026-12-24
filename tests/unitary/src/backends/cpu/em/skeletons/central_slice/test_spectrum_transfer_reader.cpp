// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/spectrum_transfer_reader.hpp> // editorconfig-checker-disable-line

#include <cstddef>
#include <limits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

const float not_a_number = std::numeric_limits<float>::quiet_NaN();

} // anonymous namespace

TEST_CASE(
	"spectrum_transfer_reader should read a contiguous image where it is",
	"[spectrum_transfer_reader]"
)
{
	const std::vector<float> images(2 * 4 * 3, 1.0F);
	const spectrum_transfer_table table(
		operand_core(2, {{ 4, 3, 1 }}, {{ 3, 1, 0 }}),
		slice_disc(4, 1)
	);
	spectrum_transfer_reader<float> reader(table);

	CHECK( reader.read(images.data() + 12, 1) == images.data() + 12 );
	CHECK( reader.read(images.data(), 0) == images.data() );
}

TEST_CASE(
	"spectrum_transfer_reader should copy the samples of the disc of any "
	"other image into contiguous rows",
	"[spectrum_transfer_reader]"
)
{
	// Transposed images of extent 5, with a gap between their samples. The
	// rows of the shells 0 and 1 are 0, 1 and 4, of two columns each.
	const slice_disc disc(5, 1);
	const spectrum_transfer_table table(
		operand_core(2, {{ 5, 3, 1 }}, {{ 2, 10, 0 }}),
		disc
	);
	std::vector<float> images(2 * 30, not_a_number);
	const auto at = [&] (std::size_t image, std::size_t row, std::size_t column)
		-> float&
	{
		return images[image * 30 + row * 2 + column * 10];
	};
	std::size_t held = 0;
	for (std::size_t row = 0; row < 5; ++row)
	{
		for (std::ptrdiff_t k = 0; k < disc.get_column_count(row); ++k)
		{
			const auto column = static_cast<std::size_t>(k);
			at(0, row, column) = static_cast<float>(10 * row + column);
			at(1, row, column) = static_cast<float>(100 + 10 * row + column);
			++held;
		}
	}
	REQUIRE( held == 6 );
	spectrum_transfer_reader<float> reader(table);

	const auto *second = reader.read(images.data() + 30, 1);
	CHECK( second[0] == 100 );
	CHECK( second[1] == 101 );
	CHECK( second[3] == 110 );
	CHECK( second[4] == 111 );
	CHECK( second[12] == 140 );
	CHECK( second[13] == 141 );

	const auto *first = reader.read(images.data(), 0);
	CHECK( first[0] == 0 );
	CHECK( first[1] == 1 );
	CHECK( first[3] == 10 );
	CHECK( first[4] == 11 );
	CHECK( first[12] == 40 );
	CHECK( first[13] == 41 );
}

TEST_CASE(
	"spectrum_transfer_reader should keep the image of an element until it "
	"reads another one",
	"[spectrum_transfer_reader]"
)
{
	const spectrum_transfer_table table(
		operand_core(2, {{ 4, 3, 1 }}, {{ 6, 2, 0 }}),
		slice_disc(4, 1)
	);
	const std::vector<float> images(24, 3.0F);
	const std::vector<float> others(24, 5.0F);
	spectrum_transfer_reader<float> reader(table);

	const auto *image = reader.read(images.data(), 0);
	CHECK( image[0] == 3.0F );

	const auto *again = reader.read(others.data(), 0);
	CHECK( again == image );
	CHECK( again[0] == 3.0F );

	CHECK( reader.read(others.data(), 1)[0] == 5.0F );
}
