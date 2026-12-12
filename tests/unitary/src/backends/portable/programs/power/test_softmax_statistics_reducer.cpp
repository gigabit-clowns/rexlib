// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/power/softmax_statistics_reducer.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/programs/reduction/accumulate.hpp>

#include <cmath>
#include <cstddef>
#include <limits>
#include <type_traits>
#include <vector>

using namespace rexlib::portable;
using Catch::Matchers::WithinRel;

namespace
{

template <typename T>
using partial_type =
	softmax_statistics_reducer::accumulator_type<T, T>;

// Fold elements the way a backend's loop does: lift the first and
// accumulate the rest, or take the identity when there is none.
template <typename T>
softmax_statistics<T> reduce(const std::vector<T> &elements)
{
	const softmax_statistics_reducer reducer;
	auto partial = reducer.identity<partial_type<T>>();
	if (!elements.empty())
	{
		partial = reducer.lift<partial_type<T>>(elements[0]);
		for (std::size_t i = 1; i < elements.size(); ++i)
		{
			partial = accumulate(reducer, partial, elements[i]);
		}
	}
	return reducer.finalize(partial, elements.size());
}

} // anonymous namespace

TEST_CASE(
	"softmax_statistics_reducer should finalize to the largest element and "
	"to the sum of the exponentials relative to it",
	"[softmax_statistics_reducer]"
)
{
	const auto expected = 1.0 + std::exp(-2.0) + std::exp(-1.0);

	const auto singles = reduce(std::vector<float>{ 1.0F, 3.0F, 2.0F });
	CHECK( singles.largest == 3.0F );
	CHECK_THAT(
		singles.divisor,
		WithinRel(static_cast<float>(expected), 1.0e-6F)
	);
	CHECK(
		std::is_same<decltype(singles), const softmax_statistics<float>>::value
	);

	const auto doubles = reduce(std::vector<double>{ 1.0, 3.0, 2.0 });
	CHECK( doubles.largest == 3.0 );
	CHECK_THAT( doubles.divisor, WithinRel(expected, 1.0e-14) );
}

TEST_CASE(
	"softmax_statistics_reducer should round the sum to the type of the "
	"largest element once",
	"[softmax_statistics_reducer]"
)
{
	const softmax_statistics_reducer reducer;
	const partial_type<float> partial{ 0.5F, 1.0 / 3.0 };

	CHECK(
		reducer.finalize(partial, 2).divisor ==
		static_cast<float>(1.0 + 1.0 / 3.0)
	);
}

TEST_CASE(
	"softmax_statistics_reducer should count every largest element in the "
	"sum",
	"[softmax_statistics_reducer]"
)
{
	const auto statistics =
		reduce(std::vector<float>{ 5.0F, 5.0F, -1000.0F, 5.0F });

	CHECK( statistics.largest == 5.0F );
	CHECK( statistics.divisor == 3.0F );
}

TEST_CASE(
	"softmax_statistics_reducer should give a divisor that is not a number "
	"when the largest element is not finite",
	"[softmax_statistics_reducer]"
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

	CHECK( std::isnan(reduce(elements).divisor) );
}
