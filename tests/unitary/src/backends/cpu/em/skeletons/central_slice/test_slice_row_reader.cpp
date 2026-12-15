// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_row_reader.hpp>

#include <core/layout/operand_core.hpp>

#include <complex>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

using sample_list = std::vector<std::complex<double>>;

/**
 * @brief Samples that each differ from the others: the sample at a
 * position holds the position and its opposite.
 */
sample_list make_numbered_samples(std::size_t sample_count)
{
	sample_list result;
	result.reserve(sample_count);
	for (std::size_t position = 0; position < sample_count; ++position)
	{
		const auto value = static_cast<double>(position);
		result.emplace_back(value, -value);
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"slice_row_reader should read a row whose columns are contiguous where "
	"it is",
	"[slice_row_reader]"
)
{
	const auto samples = make_numbered_samples(4 * 3);

	SECTION( "with rows stored forwards" )
	{
		slice_row_reader<double> reader(
			operand_core(2, {{ 4, 3, 1 }}, {{ 3, 1, 0 }})
		);

		CHECK( reader.read(samples.data(), 0, 3) == samples.data() );
		CHECK( reader.read(samples.data(), 2, 3) == samples.data() + 6 );
		CHECK( reader.read(samples.data(), 3, 1) == samples.data() + 9 );
	}

	SECTION( "with rows stored backwards" )
	{
		slice_row_reader<double> reader(
			operand_core(2, {{ 4, 3, 1 }}, {{ -3, 1, 0 }})
		);
		const auto *first = samples.data() + 9;

		CHECK( reader.read(first, 0, 3) == samples.data() + 9 );
		CHECK( reader.read(first, 3, 3) == samples.data() );
	}
}

TEST_CASE(
	"slice_row_reader should gather a row whose columns are not contiguous",
	"[slice_row_reader]"
)
{
	// 3 rows of 4 samples, of which an image holds every other one.
	const auto samples = make_numbered_samples(3 * 8);

	SECTION( "with columns that skip a sample" )
	{
		slice_row_reader<double> reader(
			operand_core(2, {{ 3, 4, 1 }}, {{ 8, 2, 0 }})
		);

		const auto *row = reader.read(samples.data(), 1, 4);

		CHECK( row[0] == samples[8] );
		CHECK( row[1] == samples[10] );
		CHECK( row[2] == samples[12] );
		CHECK( row[3] == samples[14] );
	}

	SECTION( "with columns stored backwards" )
	{
		slice_row_reader<double> reader(
			operand_core(2, {{ 3, 4, 1 }}, {{ 8, -1, 0 }})
		);

		const auto *row = reader.read(samples.data() + 3, 2, 4);

		CHECK( row[0] == samples[19] );
		CHECK( row[1] == samples[18] );
		CHECK( row[2] == samples[17] );
		CHECK( row[3] == samples[16] );
	}

	SECTION( "with rows stored backwards" )
	{
		slice_row_reader<double> reader(
			operand_core(2, {{ 3, 4, 1 }}, {{ -8, 2, 0 }})
		);

		const auto *row = reader.read(samples.data() + 16, 2, 4);

		CHECK( row[0] == samples[0] );
		CHECK( row[3] == samples[6] );
	}
}

TEST_CASE(
	"slice_row_reader should leave the image as it is",
	"[slice_row_reader]"
)
{
	const auto samples = make_numbered_samples(2 * 6);
	const auto expected = samples;
	slice_row_reader<double> reader(
		operand_core(2, {{ 2, 3, 1 }}, {{ 6, 2, 0 }})
	);

	const auto *row = reader.read(samples.data(), 1, 3);

	CHECK( samples == expected );
	CHECK( (row < samples.data() || row >= samples.data() + samples.size()) );
}

TEST_CASE(
	"slice_row_reader should read no more samples of a row than it is "
	"asked for",
	"[slice_row_reader]"
)
{
	// The image ends after the second sample of its last row.
	const sample_list samples = {
		{ 1.0, 2.0 }, { 0.0, 0.0 }, { 3.0, 4.0 }, { 0.0, 0.0 },
		{ 5.0, 6.0 }, { 0.0, 0.0 }, { 7.0, 8.0 }
	};
	slice_row_reader<double> reader(
		operand_core(2, {{ 2, 3, 1 }}, {{ 4, 2, 0 }})
	);

	const auto *row = reader.read(samples.data(), 1, 2);

	CHECK( row[0] == std::complex<double>(5.0, 6.0) );
	CHECK( row[1] == std::complex<double>(7.0, 8.0) );
}

TEST_CASE(
	"slice_row_reader should give each read the samples of its own row",
	"[slice_row_reader]"
)
{
	const auto samples = make_numbered_samples(2 * 6);
	slice_row_reader<float> reader(
		operand_core(2, {{ 2, 3, 1 }}, {{ 6, 2, 0 }})
	);
	std::vector<std::complex<float>> narrow(samples.size());
	for (std::size_t position = 0; position < samples.size(); ++position)
	{
		narrow[position] = std::complex<float>(samples[position]);
	}

	reader.read(narrow.data(), 0, 3);
	const auto *row = reader.read(narrow.data(), 1, 3);

	CHECK( row[0] == narrow[6] );
	CHECK( row[1] == narrow[8] );
	CHECK( row[2] == narrow[10] );
}
