// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/programs/power/softmax/softmax_reduction_kernel.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

using namespace rexlib::cpu;
using Catch::Matchers::WithinRel;

namespace
{

// Fold elements the way run_reduction_loop does, and return the largest
// element and the divisor.
template <typename T>
std::array<double, 2> reduce(const std::vector<T> &elements)
{
	const softmax_reduction_kernel kernel;
	T largest{};
	double sum = 0.0;
	if (elements.empty())
	{
		kernel.identity(largest, sum);
	}
	else
	{
		kernel.seed(largest, sum, &elements[0]);
		for (std::size_t i = 1; i < elements.size(); ++i)
		{
			kernel.combine(largest, sum, &elements[i]);
		}
	}

	std::array<double, 2> statistics = {{ 0.0, 0.0 }};
	kernel.finalize(
		&statistics[0],
		&statistics[1],
		largest,
		sum,
		elements.size()
	);
	return statistics;
}

} // anonymous namespace

TEST_CASE(
	"softmax_reduction_kernel should finalize to the largest element and "
	"to the sum of the exponentials relative to it",
	"[softmax_reduction_kernel]"
)
{
	const auto expected = 1.0 + std::exp(-2.0) + std::exp(-1.0);

	const auto singles = reduce(std::vector<float>{ 1.0F, 3.0F, 2.0F });
	CHECK( singles[0] == 3.0 );
	CHECK_THAT( singles[1], WithinRel(expected, 1.0e-6) );

	const auto doubles = reduce(std::vector<double>{ 1.0, 3.0, 2.0 });
	CHECK( doubles[0] == 3.0 );
	CHECK_THAT( doubles[1], WithinRel(expected, 1.0e-14) );
}

TEST_CASE(
	"softmax_reduction_kernel should count every largest element in the "
	"sum",
	"[softmax_reduction_kernel]"
)
{
	const auto statistics =
		reduce(std::vector<float>{ 5.0F, 5.0F, -1000.0F, 5.0F });

	CHECK( statistics[0] == 5.0 );
	CHECK( statistics[1] == 3.0 );
}

TEST_CASE(
	"softmax_reduction_kernel should give a sum that is not a number when "
	"the largest element is not finite",
	"[softmax_reduction_kernel]"
)
{
	const auto highest = std::numeric_limits<float>::infinity();
	const auto unordered = std::numeric_limits<float>::quiet_NaN();
	const auto elements = GENERATE_COPY(
		std::vector<float>{ 1.0F, highest },
		std::vector<float>{ highest, highest },
		std::vector<float>{ -highest, -highest },
		std::vector<float>{ unordered, 1.0F },
		std::vector<float>{ 1.0F, unordered },
		std::vector<float>{}
	);

	CHECK( std::isnan(reduce(elements)[1]) );
}
