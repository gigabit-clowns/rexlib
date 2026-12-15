// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_extractor.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_extraction_kernel.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/loops/loop_schedule.hpp>

#include "fixtures/slice_extraction_cases.hpp"

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

using complex_type = std::complex<double>;
using transform_type = std::array<double, 12>;

const transform_type skewed_transform = {{
	0.8, -0.5, 0.3, 1.25,
	0.4, 0.9, -0.2, -0.75,
	0.1, 0.3, 1.1, 0
}};

std::ptrdiff_t shell_of(std::size_t row, std::size_t column, std::size_t n)
{
	const auto k_x = static_cast<double>(column);
	const auto k_y = row < (n + 1) / 2
		? static_cast<double>(row)
		: static_cast<double>(row) - static_cast<double>(n);
	return static_cast<std::ptrdiff_t>(
		std::floor(std::sqrt(k_x * k_x + k_y * k_y) + 0.5)
	);
}

operand_core make_slice_core(std::size_t n)
{
	const auto h = n / 2 + 1;
	return operand_core(
		2, {{ n, h, 1 }}, {{ static_cast<std::ptrdiff_t>(h), 1, 0 }}
	);
}

operand_core make_volume_core(std::size_t n)
{
	const auto h = n / 2 + 1;
	return operand_core(
		3,
		{{ n, n, h }},
		{{
			static_cast<std::ptrdiff_t>(n * h),
			static_cast<std::ptrdiff_t>(h),
			1
		}}
	);
}

operand_core make_transform_core()
{
	return operand_core(2, {{ 3, 4, 1 }}, {{ 4, 1, 0 }});
}

slice_extractor<double> make_extractor(std::size_t n, std::size_t big)
{
	return slice_extractor<double>(
		em::gridding_window::linear(),
		make_slice_core(n),
		make_volume_core(big),
		make_transform_core()
	);
}

/**
 * @brief Extract one slice of extent n from a contiguous volume twice as
 * large, up to a last shell.
 */
std::vector<complex_type> extract_slice(
	std::size_t n,
	const std::vector<complex_type> &values,
	const double *weights,
	std::ptrdiff_t weight_stride,
	std::ptrdiff_t last_shell
)
{
	std::vector<complex_type> result(n * (n / 2 + 1), complex_type(-7, -7));
	const auto extractor = make_extractor(n, 2 * n);
	const auto volume =
		make_prepared_volume(values, 2 * n, extractor.get_guard());
	extractor.extract(
		loop_schedule(),
		result.data(),
		volume,
		skewed_transform.data(),
		weights,
		weight_stride,
		slice_disc(n, last_shell)
	);
	return result;
}

} // anonymous namespace

TEST_CASE(
	"slice_extractor should cost a window of voxels per element of a slice, "
	"and have a row per row of the slice",
	"[slice_extractor]"
)
{
	const auto extractor = make_extractor(8, 16);

	CHECK( extractor.get_slice_cost() == 8 * 5 * 8 );
	CHECK( extractor.get_row_count() == 8 );
}

TEST_CASE(
	"slice_extractor should ask for the taps of the window and the reach of "
	"the disc beyond half the volume as guard planes",
	"[slice_extractor]"
)
{
	CHECK( make_extractor(8, 16).get_guard() == 2 + 1 );
	CHECK( make_extractor(8, 17).get_guard() == 2 + 2 );
	CHECK( make_extractor(8, 8).get_guard() == 2 + 1 );
	CHECK( make_extractor(16, 8).get_guard() == 2 + 1 );
}

TEST_CASE(
	"slice_extractor should extract the same slice from a form with no "
	"guard planes, reading each voxel",
	"[slice_extractor]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const auto h = n / 2 + 1;
	const auto values = make_half_spectrum(2 * n, 13);
	const std::vector<double> weights(h, 1.0);
	const auto extractor = make_extractor(n, 2 * n);

	std::vector<complex_type> guarded(n * h);
	std::vector<complex_type> bare(n * h);
	const auto read = [&] (std::size_t guard, std::vector<complex_type> &out)
	{
		extractor.extract(
			loop_schedule(),
			out.data(),
			make_prepared_volume(values, 2 * n, guard),
			skewed_transform.data(),
			weights.data(),
			1,
			slice_disc(n, static_cast<std::ptrdiff_t>(h) - 1)
		);
	};
	read(extractor.get_guard(), guarded);
	read(0, bare);

	for (std::size_t i = 0; i < guarded.size(); ++i)
	{
		INFO( "element " << i );
		CHECK( std::abs(guarded[i] - bare[i]) <= 1e-12 );
	}
}

TEST_CASE(
	"slice_extractor should extract the slice of the extraction kernel when "
	"its disc ends at the last shell with a weight",
	"[slice_extractor]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const auto h = n / 2 + 1;
	const auto values = make_half_spectrum(2 * n, 11);
	std::vector<double> weights(h, 0.0);
	weights[0] = 0.5;
	weights[1] = 2.0;
	weights[2] = 1.5;

	const slice_extraction_kernel<double> kernel(
		em::gridding_window::linear(),
		make_slice_core(n),
		make_volume_core(2 * n),
		make_transform_core(),
		1
	);
	std::vector<complex_type> expected(n * h, complex_type(-7, -7));
	kernel(
		loop_schedule(),
		expected.data(),
		make_prepared_volume(values, 2 * n, kernel.get_guard()),
		skewed_transform.data(),
		weights.data()
	);

	CHECK( extract_slice(n, values, weights.data(), 1, 2) == expected );
}

TEST_CASE(
	"slice_extractor should write 0 outside its disc, whatever the weights "
	"of the shells beyond it",
	"[slice_extractor]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const auto h = n / 2 + 1;
	const auto values = make_half_spectrum(2 * n, 12);
	const std::vector<double> weights(h, 1.0);

	const auto whole = extract_slice(
		n, values, weights.data(), 1, static_cast<std::ptrdiff_t>(h) - 1
	);
	const auto clipped = extract_slice(n, values, weights.data(), 1, 2);

	std::size_t extracted = 0;
	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		INFO( "n " << n << " row " << row << " column " << column );
		if (shell_of(row, column, n) <= 2)
		{
			CHECK( clipped[row * h + column] == whole[row * h + column] );
			++extracted;
		}
		else
		{
			CHECK( clipped[row * h + column] == complex_type(0, 0) );
		}
	}
	CHECK( extracted == 13 );
}

TEST_CASE(
	"slice_extractor should give every shell the one weight it reads with a "
	"stride of 0",
	"[slice_extractor]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const auto values = make_half_spectrum(2 * n, 13);
	const std::vector<double> weights(h, 1.0);
	const double unit = 1.0;

	CHECK(
		extract_slice(n, values, &unit, 0, 3) ==
		extract_slice(n, values, weights.data(), 1, 3)
	);
}

TEST_CASE(
	"slice_extractor should write a slice of zeros into an empty disc",
	"[slice_extractor]"
)
{
	const std::size_t n = 8;
	const auto values = make_half_spectrum(2 * n, 14);
	const double unit = 1.0;

	const auto result = extract_slice(n, values, &unit, 0, -1);

	CHECK( result == std::vector<complex_type>(result.size()) );
}
