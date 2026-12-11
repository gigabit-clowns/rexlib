// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/reduction/accumulate.hpp>
#include <rexlib/backends/portable/programs/reduction/logsumexp_reducer.hpp>

#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <type_traits>
#include <vector>

using namespace rexlib;
using namespace rexlib::portable;
using Catch::Matchers::WithinULP;

namespace
{

template <typename T>
using compute_type = typename cpu::element_compute_type<T>::type;

template <typename T>
using partial_type = logsumexp_reducer::accumulator_type<
	compute_type<T>,
	compute_type<T>
>;

// Fold elements the way the CPU's loop does: lift the first and accumulate
// the rest, or take the identity when there is none.
template <typename T>
partial_type<T> fold(const std::vector<T> &elements)
{
	const logsumexp_reducer reducer;
	if (elements.empty())
	{
		return reducer.identity<partial_type<T>>();
	}

	auto partial = reducer.lift<partial_type<T>>(cpu::load(&elements[0]));
	for (std::size_t i = 1; i < elements.size(); ++i)
	{
		partial = accumulate(reducer, partial, cpu::load(&elements[i]));
	}
	return partial;
}

template <typename T>
T finish(const partial_type<T> &partial, std::size_t element_count)
{
	T answer{};
	cpu::store(&answer, logsumexp_reducer().finalize(partial, element_count));
	return answer;
}

template <typename T>
T reduce(const std::vector<T> &elements)
{
	return finish<T>(fold(elements), elements.size());
}

// Fold one element repeated, without holding the repetitions.
template <typename T>
T reduce_repeated(T element, std::size_t repetitions)
{
	const logsumexp_reducer reducer;
	auto partial = reducer.lift<partial_type<T>>(cpu::load(&element));
	for (std::size_t i = 1; i < repetitions; ++i)
	{
		partial = accumulate(reducer, partial, cpu::load(&element));
	}
	return finish<T>(partial, repetitions);
}

// Fold the elements before and after a position apart, and merge the two.
template <typename T>
T reduce_in_two(
	const std::vector<T> &elements,
	std::size_t position,
	bool merges_into_second
)
{
	const logsumexp_reducer reducer;
	const auto first = fold(
		std::vector<T>(elements.begin(), elements.begin() + position)
	);
	const auto second = fold(
		std::vector<T>(elements.begin() + position, elements.end())
	);
	return finish<T>(
		merges_into_second
			? reducer.merge(second, first)
			: reducer.merge(first, second),
		elements.size()
	);
}

// The largest element plus the log1p of the exponentials of the others
// relative to it, in extended precision.
template <typename T>
long double stable_form(const std::vector<T> &elements)
{
	const auto top = std::max_element(elements.begin(), elements.end());
	long double others = 0.0L;
	for (auto it = elements.begin(); it != elements.end(); ++it)
	{
		if (it != top)
		{
			others += std::exp(
				static_cast<long double>(*it) -
				static_cast<long double>(*top)
			);
		}
	}
	return static_cast<long double>(*top) + std::log1p(others);
}

} // anonymous namespace

TEST_CASE(
	"logsumexp_reducer keeps the largest element in the type the input is "
	"computed in and the sum in double",
	"[logsumexp_reducer]"
)
{
	STATIC_REQUIRE(
		std::is_same<
			partial_type<float>,
			logsumexp_accumulator<float>
		>::value
	);
	STATIC_REQUIRE(
		std::is_same<
			partial_type<float16_t>,
			logsumexp_accumulator<compute_type<float16_t>>
		>::value
	);
	STATIC_REQUIRE(
		std::is_same<decltype(partial_type<double>::sum), double>::value
	);
	STATIC_REQUIRE(
		has_accumulate<logsumexp_reducer, partial_type<float>, float>::value
	);
}

TEST_CASE(
	"logsumexp_reducer should agree with the stable form on moderate "
	"elements",
	"[logsumexp_reducer]"
)
{
	const std::vector<float> singles =
		{ -1.5F, 0.25F, 3.0F, 2.75F, -7.0F, 0.5F, 3.0F };
	const std::vector<double> doubles =
		{ -1.5, 0.25, 3.0, 2.75, -7.0, 0.5, 3.0 };

	CHECK_THAT(
		reduce(singles),
		WithinULP(static_cast<float>(stable_form(singles)), 2)
	);
	CHECK_THAT(
		reduce(doubles),
		WithinULP(static_cast<double>(stable_form(doubles)), 4)
	);
}

TEST_CASE(
	"logsumexp_reducer should not overflow where the exponentials do",
	"[logsumexp_reducer]"
)
{
	const auto largest_single = std::numeric_limits<float>::max();
	const auto largest_double = std::numeric_limits<double>::max();

	const std::vector<float> high = { 99998.0F, 100000.0F, 99999.0F };
	CHECK_THAT(
		reduce(high),
		WithinULP(static_cast<float>(stable_form(high)), 2)
	);

	const std::vector<float> low = { -100001.0F, -100000.0F };
	CHECK_THAT(
		reduce(low),
		WithinULP(static_cast<float>(stable_form(low)), 2)
	);

	CHECK(
		reduce(std::vector<float>{ largest_single, largest_single }) ==
		largest_single
	);
	CHECK(
		reduce(std::vector<float>{ -largest_single, largest_single }) ==
		largest_single
	);
	CHECK(
		reduce(std::vector<float>{ -largest_single, -largest_single }) ==
		-largest_single
	);
	CHECK(
		reduce(std::vector<double>{ largest_double, -largest_double }) ==
		largest_double
	);
}

TEST_CASE(
	"logsumexp_reducer should return one element as it is",
	"[logsumexp_reducer]"
)
{
	const auto element = GENERATE(3.7F, -1.0e-30F, 2.5e30F, -0.3F);

	CHECK( reduce(std::vector<float>{ element }) == element );
}

TEST_CASE(
	"logsumexp_reducer should keep the small part a dominant element "
	"leaves",
	"[logsumexp_reducer]"
)
{
	const auto elements = GENERATE(
		std::vector<float>{ -40.0F, 0.0F },
		std::vector<float>{ 0.0F, -40.0F }
	);

	const auto answer = reduce(elements);

	CHECK( answer > 0.0F );
	CHECK_THAT(
		answer,
		WithinULP(static_cast<float>(std::exp(-40.0L)), 2)
	);
}

TEST_CASE(
	"logsumexp_reducer should count equal elements beyond the precision of "
	"their type",
	"[logsumexp_reducer]"
)
{
	// A sum of ones in float stops growing at 2^24, and in float16 at 2^11.
	// 2^25 equal elements are made by merging a partial accumulation with
	// a copy of itself 25 times; 1001 more are then added one by one.
	const logsumexp_reducer reducer;
	const float element = 2.5F;
	auto partial = reducer.lift<partial_type<float>>(element);
	for (int doubling = 0; doubling < 25; ++doubling)
	{
		partial = reducer.merge(partial, partial);
	}
	for (int added = 0; added < 1001; ++added)
	{
		partial = accumulate(reducer, partial, element);
	}
	const auto element_count = (std::size_t(1) << 25) + 1001;

	CHECK_THAT(
		finish<float>(partial, element_count),
		WithinULP(
			static_cast<float>(
				2.5 + std::log(static_cast<double>(element_count))
			),
			1
		)
	);

	const auto half_answer = reduce_repeated(float16_t(1.5F), 5000);
	float16_t half_expected{};
	cpu::store(&half_expected, static_cast<float>(1.5 + std::log(5000.0)));
	CHECK( cpu::load(&half_answer) == cpu::load(&half_expected) );
}

TEST_CASE(
	"logsumexp_reducer should stay accurate on a long run in any order",
	"[logsumexp_reducer]"
)
{
	// In an ascending run every element exceeds the ones before it, so the
	// sum is rescaled at each of them. In a descending run none does.
	const std::size_t length = 100000;
	const auto stride = GENERATE(std::size_t(1), 99999, 7919);
	std::vector<float> elements(length);
	for (std::size_t i = 0; i < length; ++i)
	{
		elements[i] = static_cast<float>((i * stride) % length) * 1.0e-4F;
	}

	CHECK_THAT(
		reduce(elements),
		WithinULP(static_cast<float>(stable_form(elements)), 2)
	);
}

TEST_CASE(
	"logsumexp_reducer should merge partial accumulations in either order",
	"[logsumexp_reducer]"
)
{
	const std::vector<double> elements =
		{ 2.0, -3.5, 7.25, 7.25, 0.0, -11.0, 6.5, 7.25 };
	const auto position = GENERATE(std::size_t(1), 3, 4, 7);
	const auto merges_into_second = GENERATE(false, true);

	CHECK_THAT(
		reduce_in_two(elements, position, merges_into_second),
		WithinULP(static_cast<double>(stable_form(elements)), 4)
	);
}

TEST_CASE(
	"logsumexp_reducer should leave accumulators as they were when it "
	"merges the identity",
	"[logsumexp_reducer]"
)
{
	const logsumexp_reducer reducer;
	const auto elements = GENERATE(
		std::vector<float>{ 1.0F, 2.0F, 3.0F },
		std::vector<float>{ -std::numeric_limits<float>::infinity() },
		std::vector<float>{ std::numeric_limits<float>::infinity(), 1.0F },
		std::vector<float>{}
	);
	const auto expected = fold(elements);
	const auto identity = reducer.identity<partial_type<float>>();

	const auto after = reducer.merge(expected, identity);
	CHECK( after.largest == expected.largest );
	CHECK( after.sum == expected.sum );

	const auto before = reducer.merge(identity, expected);
	CHECK( before.largest == expected.largest );
	CHECK( before.sum == expected.sum );
}

TEST_CASE(
	"logsumexp_reducer should add nothing for an element that is -inf",
	"[logsumexp_reducer]"
)
{
	const auto lowest = -std::numeric_limits<float>::infinity();

	CHECK(
		reduce(std::vector<float>{ lowest, 1.0F, lowest, 2.0F }) ==
		reduce(std::vector<float>{ 1.0F, 2.0F })
	);
	CHECK( reduce(std::vector<float>{ 0.75F, lowest }) == 0.75F );
	CHECK( reduce(std::vector<float>{ lowest, lowest, lowest }) == lowest );
	CHECK( reduce(std::vector<float>{}) == lowest );
}

TEST_CASE(
	"logsumexp_reducer should give +inf when an element is +inf",
	"[logsumexp_reducer]"
)
{
	const auto highest = std::numeric_limits<float>::infinity();

	CHECK( reduce(std::vector<float>{ highest }) == highest );
	CHECK( reduce(std::vector<float>{ 1.0F, highest, 2.0F }) == highest );
	CHECK( reduce(std::vector<float>{ highest, 1.0F }) == highest );
	CHECK( reduce(std::vector<float>{ highest, highest }) == highest );
	CHECK( reduce(std::vector<float>{ -highest, highest }) == highest );
	CHECK( reduce_in_two<float>({ highest, highest }, 1, false) == highest );
}

TEST_CASE(
	"logsumexp_reducer should give a not-a-number when an element is one",
	"[logsumexp_reducer]"
)
{
	const auto unordered = std::numeric_limits<float>::quiet_NaN();
	const auto highest = std::numeric_limits<float>::infinity();
	const auto elements = GENERATE_COPY(
		std::vector<float>{ unordered },
		std::vector<float>{ unordered, 1.0F, 2.0F },
		std::vector<float>{ 1.0F, unordered, 2.0F },
		std::vector<float>{ 1.0F, 2.0F, unordered },
		std::vector<float>{ highest, unordered },
		std::vector<float>{ unordered, -highest }
	);

	CHECK( std::isnan(reduce(elements)) );
	CHECK( std::isnan(reduce_in_two(elements, elements.size() / 2, false)) );
	CHECK( std::isnan(reduce_in_two(elements, elements.size() / 2, true)) );
}
