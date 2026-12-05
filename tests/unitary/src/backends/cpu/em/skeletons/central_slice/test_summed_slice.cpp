// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/summed_slice.hpp>

#include <algorithm>
#include <complex>
#include <cstddef>
#include <vector>

using namespace rexlib::cpu;

TEST_CASE(
	"summed_slice should start empty, with no shell marked",
	"[summed_slice]"
)
{
	const summed_slice<float> sum(6);

	CHECK( sum.get_extent() == 6 );
	CHECK( sum.get_last_shell() == -1 );
	CHECK(
		std::all_of(
			sum.get_numerator(),
			sum.get_numerator() + 24,
			[] (const std::complex<float> &value)
			{
				return value == std::complex<float>();
			}
		)
	);
	CHECK(
		std::all_of(
			sum.get_denominator(),
			sum.get_denominator() + 24,
			[] (float value) { return value == 0.0f; }
		)
	);
	CHECK(
		std::vector<float>(sum.get_shells(), sum.get_shells() + 4) ==
		std::vector<float>(4, 0.0f)
	);
}

TEST_CASE(
	"summed_slice should mark the shells whose radial weight is not 0",
	"[summed_slice]"
)
{
	summed_slice<double> sum(8);
	// Strided by 2: the weights are 0.5, 0, -2, 0 and 0.
	const std::vector<double> radial = { 0.5, 9, 0, 9, -2, 9, 0, 9, 0, 9 };

	sum.add_shells(radial.data(), 2);

	CHECK(
		std::vector<double>(sum.get_shells(), sum.get_shells() + 5) ==
		std::vector<double>{ 1, 0, 1, 0, 0 }
	);
	CHECK( sum.get_last_shell() == 2 );
}

TEST_CASE(
	"summed_slice should keep the shells it has marked when it marks others",
	"[summed_slice]"
)
{
	summed_slice<double> sum(8);
	const std::vector<double> wide = { 0, 0, 0, 1, 0 };
	const std::vector<double> narrow = { 1, 1, 0, 0, 0 };
	sum.add_shells(wide.data(), 1);

	sum.add_shells(narrow.data(), 1);

	CHECK(
		std::vector<double>(sum.get_shells(), sum.get_shells() + 5) ==
		std::vector<double>{ 1, 1, 0, 1, 0 }
	);
	CHECK( sum.get_last_shell() == 3 );
}

TEST_CASE(
	"summed_slice should forget its samples and its shells when it is "
	"emptied",
	"[summed_slice]"
)
{
	summed_slice<float> sum(4);
	const std::vector<float> radial = { 1, 1, 1 };
	sum.add_shells(radial.data(), 1);
	sum.get_numerator()[5] = std::complex<float>(1.0f, -2.0f);
	sum.get_denominator()[7] = 3.0f;

	sum.clear();

	const auto &emptied = sum;
	CHECK( emptied.get_last_shell() == -1 );
	CHECK( emptied.get_numerator()[5] == std::complex<float>() );
	CHECK( emptied.get_denominator()[7] == 0.0f );
	CHECK(
		std::vector<float>(emptied.get_shells(), emptied.get_shells() + 3) ==
		std::vector<float>(3, 0.0f)
	);
}
