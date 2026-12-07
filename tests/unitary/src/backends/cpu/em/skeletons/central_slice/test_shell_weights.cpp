// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/shell_weights.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace rexlib::cpu;

namespace
{

const std::vector<double> shell_values = { 10, 11, 12, 13, 14, 15, 16, 17, 18 };

std::size_t shell_of(std::ptrdiff_t k_x, std::ptrdiff_t k_y)
{
	const auto norm = std::sqrt(static_cast<double>(k_x * k_x + k_y * k_y));
	return static_cast<std::size_t>(std::floor(norm + 0.5));
}

} // anonymous namespace

TEST_CASE(
	"fill_shell_weights should give every sample the weight of its shell",
	"[shell_weights]"
)
{
	const auto k_y = GENERATE(as<std::ptrdiff_t>(), 0, 3, -3, 5);
	const auto begin = GENERATE(as<std::ptrdiff_t>(), 0, 2);
	std::vector<double> weights(4, -1.0);

	fill_shell_weights(
		shell_values.data(), 1, 8, k_y, begin, 4, weights.data()
	);

	for (std::ptrdiff_t i = 0; i < 4; ++i)
	{
		INFO( "k_y " << k_y << ", k_x " << begin + i );
		CHECK(
			weights[static_cast<std::size_t>(i)] ==
			shell_values[shell_of(begin + i, k_y)]
		);
	}
}

TEST_CASE(
	"fill_shell_weights should give 0 to the samples beyond the last shell",
	"[shell_weights]"
)
{
	std::vector<double> weights(6, -1.0);

	fill_shell_weights(shell_values.data(), 1, 4, 3, 0, 6, weights.data());

	CHECK( weights == std::vector<double>{ 13, 13, 14, 14, 0, 0 } );
}

TEST_CASE(
	"fill_shell_weights should give 0 to every sample when no shell takes "
	"its weight",
	"[shell_weights]"
)
{
	std::vector<double> weights(3, -1.0);

	fill_shell_weights(shell_values.data(), 1, -1, 0, 0, 3, weights.data());

	CHECK( weights == std::vector<double>{ 0, 0, 0 } );
}

TEST_CASE(
	"fill_shell_weights should read strided weights and fill only the "
	"samples asked for",
	"[shell_weights]"
)
{
	std::vector<float> weights(5, -1.0F);
	const std::vector<float> spread = { 1, -9, 2, -9, 3, -9, 4, -9 };

	fill_shell_weights<float>(spread.data(), 2, 3, 0, 1, 3, weights.data());

	CHECK( weights == std::vector<float>{ 2, 3, 4, -1, -1 } );
}

TEST_CASE(
	"find_last_shell should give the last shell whose weight is not 0",
	"[shell_weights]"
)
{
	const std::vector<double> weights = { 1, 0, 2, 0, 0 };
	const std::vector<double> full = { 1, 1, 1 };

	CHECK( find_last_shell(weights.data(), 1, weights.size()) == 2 );
	CHECK( find_last_shell(full.data(), 1, full.size()) == 2 );
}

TEST_CASE(
	"find_last_shell should give -1 when every weight is 0",
	"[shell_weights]"
)
{
	const std::vector<float> weights = { 0, 0, 0 };

	CHECK( find_last_shell(weights.data(), 1, weights.size()) == -1 );
	CHECK( find_last_shell(weights.data(), 1, 0) == -1 );
}

TEST_CASE(
	"find_last_shell should read strided weights",
	"[shell_weights]"
)
{
	const std::vector<double> weights = { 1, 9, 2, 9, 0, 9 };
	const double one = 1.0;

	CHECK( find_last_shell(weights.data(), 2, 3) == 1 );
	CHECK( find_last_shell(weights.data() + 4, -2, 3) == 2 );
	CHECK( find_last_shell(&one, 0, 4) == 3 );
}
