// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <hwy/highway.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <random>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>

using namespace rexlib::cpu;

namespace
{

/**
 * @brief Makes Highway choose one target while it lives.
 */
class chosen_target
{
public:
	explicit chosen_target(std::int64_t target)
	{
		hwy::SetSupportedTargetsForTest(target);
	}

	~chosen_target()
	{
		hwy::SetSupportedTargetsForTest(0);
	}

	chosen_target(const chosen_target &other) = delete;
	chosen_target& operator=(const chosen_target &other) = delete;
};

/// The type a reference is computed in.
template <typename T>
using reference_type = typename std::conditional<
	std::is_same<T, float>::value,
	double,
	long double
>::type;

/// The distance a reference in double precision may add of its own.
template <typename T>
std::int64_t get_reference_slack()
{
	return
		std::numeric_limits<reference_type<T>>::digits >
		std::numeric_limits<T>::digits ? 0 : 1;
}

/// The place of a value in the order of the floating point numbers.
template <typename T>
std::int64_t get_rank(T value)
{
	using bits_type = typename std::conditional<
		sizeof(T) == sizeof(std::int32_t),
		std::int32_t,
		std::int64_t
	>::type;
	bits_type bits = 0;
	const auto magnitude = std::abs(value);
	std::memcpy(&bits, &magnitude, sizeof(bits));
	return std::signbit(value) ? -std::int64_t(bits) : std::int64_t(bits);
}

/// How many values apart two values are. None when both are NaN.
template <typename T>
std::int64_t measure_distance(T x, T y)
{
	if (std::isnan(x) || std::isnan(y))
	{
		return std::isnan(x) && std::isnan(y)
			? 0
			: std::numeric_limits<std::int64_t>::max();
	}
	const auto distance = static_cast<double>(get_rank(x)) -
		static_cast<double>(get_rank(y));
	return std::abs(distance) > 1e18
		? std::numeric_limits<std::int64_t>::max()
		: std::abs(get_rank(x) - get_rank(y));
}

/// Whether two values have the same bits, or are both NaN.
template <typename T>
bool are_same(T x, T y)
{
	return
		(std::isnan(x) && std::isnan(y)) ||
		(x == y && std::signbit(x) == std::signbit(y));
}

struct unary_case
{
	unary_elementary_function function;
	std::string name;

	/// The largest distance, on x86 and on ARM.
	std::int64_t distance;
	std::int64_t arm_distance;

	/// The bounds of the arguments, in single and in double precision.
	std::array<double, 2> lower;
	std::array<double, 2> upper;

	template <typename T>
	T get_lower() const
	{
		return static_cast<T>(lower[std::is_same<T, float>::value ? 0 : 1]);
	}

	template <typename T>
	T get_upper() const
	{
		return static_cast<T>(upper[std::is_same<T, float>::value ? 0 : 1]);
	}

	std::int64_t get_distance() const
	{
		return HWY_ARCH_ARM ? arm_distance : distance;
	}
};

template <typename T>
T evaluate(unary_elementary_function function, T x)
{
	switch (function)
	{
	case unary_elementary_function::exp: return std::exp(x);
	case unary_elementary_function::exp2: return std::exp2(x);
	case unary_elementary_function::expm1: return std::expm1(x);
	case unary_elementary_function::log: return std::log(x);
	case unary_elementary_function::log2: return std::log2(x);
	case unary_elementary_function::log10: return std::log10(x);
	case unary_elementary_function::log1p: return std::log1p(x);
	case unary_elementary_function::sin: return std::sin(x);
	case unary_elementary_function::cos: return std::cos(x);
	case unary_elementary_function::sinh: return std::sinh(x);
	case unary_elementary_function::tanh: return std::tanh(x);
	case unary_elementary_function::asin: return std::asin(x);
	case unary_elementary_function::acos: return std::acos(x);
	case unary_elementary_function::atan: return std::atan(x);
	case unary_elementary_function::asinh: return std::asinh(x);
	case unary_elementary_function::acosh: return std::acosh(x);
	case unary_elementary_function::atanh: return std::atanh(x);
	}
	return T();
}

template <typename T>
T evaluate(binary_elementary_function function, T x, T y)
{
	return function == binary_elementary_function::atan2
		? std::atan2(x, y)
		: std::hypot(x, y);
}

const double float_max = std::numeric_limits<float>::max();
const double double_max = std::numeric_limits<double>::max();
const double below_one_float = 1.0 - std::ldexp(1.0, -24);
const double below_one_double = 1.0 - std::ldexp(1.0, -53);

/// Every function of one argument, over the arguments of its bound.
std::vector<unary_case> make_unary_cases()
{
	using f = unary_elementary_function;
	const std::array<double, 2> none = {{ 0, 0 }};
	const std::array<double, 2> largest = {{ float_max, double_max }};
	const std::array<double, 2> lowest = {{ -float_max, -double_max }};
	const std::array<double, 2> one = {{ 1, 1 }};
	const std::array<double, 2> minus_one = {{ -1, -1 }};
	const std::array<double, 2> turns = {{ 39000, 39000 }};
	const std::array<double, 2> minus_turns = {{ -39000, -39000 }};
	const std::array<double, 2> exp_upper = {{ 104, 706 }};
	return {
		{ f::exp, "exp", 1, 1, lowest, exp_upper },
		{ f::exp2, "exp2", 2, 2, lowest, {{ 128, 1024 }} },
		{ f::expm1, "expm1", 4, 4, lowest, exp_upper },
		{ f::log, "log", 4, 4, none, largest },
		{ f::log2, "log2", 2, 2, none, largest },
		{ f::log10, "log10", 2, 2, none, largest },
		{ f::log1p, "log1p", 2, 3, none, largest },
		{ f::sin, "sin", 3, 3, minus_turns, turns },
		{ f::cos, "cos", 3, 4, minus_turns, turns },
		{ f::sinh, "sinh", 4, 4, {{ -88.7228, -709 }}, {{ 88.7228, 709 }} },
		{ f::tanh, "tanh", 4, 4, lowest, largest },
		{ f::asin, "asin", 2, 2, minus_one, one },
		{ f::acos, "acos", 2, 3, minus_one, one },
		{ f::atan, "atan", 3, 3, lowest, largest },
		{ f::asinh, "asinh", 3, 3, lowest, largest },
		{ f::acosh, "acosh", 3, 3, one, largest },
		{
			f::atanh, "atanh", 3, 4,
			{{ -below_one_float, -below_one_double }},
			{{ below_one_float, below_one_double }}
		}
	};
}

/**
 * @brief Draw values in an interval: at each scale, within a few units, and
 * across the whole of it when it is short.
 */
template <typename T>
std::vector<T> draw(T lower, T upper, std::size_t count)
{
	std::mt19937_64 generator(20);
	const auto uniform = [&generator] ()
	{
		return std::ldexp(static_cast<double>(generator() >> 11), -53);
	};
	const auto lowest_exponent = std::numeric_limits<T>::min_exponent;
	const auto exponents = std::numeric_limits<T>::max_exponent -
		lowest_exponent;

	std::vector<T> values = { lower, upper };
	const auto keep = [&] (double value)
	{
		if (value >= double(lower) && value <= double(upper))
		{
			values.push_back(static_cast<T>(value));
		}
	};
	const auto width = double(upper) / 2 - double(lower) / 2;
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto sign = generator() % 2 == 0 ? 1.0 : -1.0;
		const auto exponent = lowest_exponent +
			static_cast<int>(uniform() * exponents);
		keep(sign * std::ldexp(0.5 + 0.5 * uniform(), exponent));
		keep(sign * 4.0 * uniform());
		if (width < 1e6)
		{
			keep(double(lower) + 2 * width * uniform());
		}
		else
		{
			keep(sign * 800.0 * uniform());
		}
	}
	return values;
}

/// The arguments nearest to the multiples of pi / 2, and some around them.
template <typename T>
std::vector<T> make_quarter_turns()
{
	const auto quarter = 1.570796326794896619231321691639751442L;
	std::vector<T> values;
	for (int k = 1; k <= 24828; ++k)
	{
		const auto nearest = static_cast<T>(k * quarter);
		const auto sign = k % 3 == 0 ? T(-1) : T(1);
		values.push_back(sign * nearest);
		values.push_back(sign * std::nextafter(nearest, T(0)));
		values.push_back(sign * std::nextafter(nearest, T(39000)));
	}
	return values;
}

/// Zeros, subnormal numbers, infinities, NaN and arguments out of bounds.
template <typename T>
std::vector<T> make_special_values()
{
	using limits = std::numeric_limits<T>;
	std::vector<T> values = {
		T(0),
		limits::denorm_min(),
		limits::min() / 2,
		std::nextafter(limits::min(), T(0)),
		limits::infinity(),
		limits::quiet_NaN()
	};
	const auto count = values.size();
	for (std::size_t i = 0; i < count; ++i)
	{
		values.push_back(-values[i]);
	}
	return values;
}

template <typename T>
std::vector<T> run(
	unary_run_function<T> function,
	const std::vector<T> &arguments
)
{
	std::vector<T> results(arguments.size());
	function(results.data(), arguments.data(), arguments.size());
	return results;
}

template <typename T>
std::vector<T> run(
	binary_run_function<T> function,
	const std::vector<T> &first,
	const std::vector<T> &second
)
{
	std::vector<T> results(first.size());
	function(results.data(), first.data(), second.data(), first.size());
	return results;
}

/// Check results against references, reporting the farthest one.
template <typename T>
void check_distances(
	const std::vector<T> &results,
	const std::vector<reference_type<T>> &references,
	const std::vector<T> &arguments,
	std::int64_t distance
)
{
	REQUIRE( results.size() == references.size() );
	std::int64_t greatest = 0;
	std::size_t farthest = 0;
	for (std::size_t i = 0; i < results.size(); ++i)
	{
		const auto current =
			measure_distance(results[i], static_cast<T>(references[i]));
		if (current > greatest)
		{
			greatest = current;
			farthest = i;
		}
	}
	INFO( "argument " << farthest << ": " << arguments[farthest] );
	INFO( "result: " << results[farthest] );
	CHECK( greatest <= distance + get_reference_slack<T>() );
}

} // anonymous namespace

TEMPLATE_TEST_CASE(
	"a unary run function should lie within its distance of the exact result "
	"on every target",
	"[elementary_run_functions]",
	float,
	double
)
{
	for (const auto &test : make_unary_cases())
	{
		auto arguments = draw(
			test.get_lower<TestType>(),
			test.get_upper<TestType>(),
			8000
		);
		const auto is_periodic =
			test.function == unary_elementary_function::sin ||
			test.function == unary_elementary_function::cos;
		if (is_periodic)
		{
			const auto turns = make_quarter_turns<TestType>();
			arguments.insert(arguments.end(), turns.begin(), turns.end());
		}

		std::vector<reference_type<TestType>> references;
		for (const auto x : arguments)
		{
			references.push_back(
				evaluate<reference_type<TestType>>(test.function, x)
			);
		}

		for (const auto target : hwy::SupportedAndGeneratedTargets())
		{
			const chosen_target chosen(target);
			INFO( test.name << " on " << hwy::TargetName(target) );
			check_distances(
				run(
					resolve_run_function<TestType>(test.function),
					arguments
				),
				references,
				arguments,
				test.get_distance()
			);
		}
	}
}

TEMPLATE_TEST_CASE(
	"a binary run function should lie within its distance of the exact "
	"result on every target",
	"[elementary_run_functions]",
	float,
	double
)
{
	const auto function = GENERATE(
		binary_elementary_function::atan2,
		binary_elementary_function::hypot
	);
	const auto distance =
		function == binary_elementary_function::atan2 ? 3 : 4;

	const auto largest = std::numeric_limits<TestType>::max();
	auto first = draw(-largest, largest, 20000);
	auto second = first;
	std::rotate(second.begin(), second.begin() + 3, second.end());
	// Pairs of close magnitudes, beside those of any two.
	const auto count = first.size();
	for (std::size_t i = 0; i < count; ++i)
	{
		first.push_back(first[i]);
		second.push_back(first[i] * (TestType(1) + second[i] / largest));
	}

	std::vector<reference_type<TestType>> references;
	for (std::size_t i = 0; i < first.size(); ++i)
	{
		references.push_back(
			evaluate<reference_type<TestType>>(function, first[i], second[i])
		);
	}

	for (const auto target : hwy::SupportedAndGeneratedTargets())
	{
		const chosen_target chosen(target);
		INFO( hwy::TargetName(target) );
		check_distances(
			run(resolve_run_function<TestType>(function), first, second),
			references,
			first,
			distance
		);
	}
}

TEMPLATE_TEST_CASE(
	"a unary run function should give what the C library gives for special "
	"values and arguments out of its bounds",
	"[elementary_run_functions]",
	float,
	double
)
{
	const auto largest = std::numeric_limits<TestType>::max();
	for (const auto &test : make_unary_cases())
	{
		auto arguments = make_special_values<TestType>();
		const auto lower = test.get_lower<TestType>();
		const auto upper = test.get_upper<TestType>();
		if (lower > -largest)
		{
			arguments.push_back(std::nextafter(lower, -largest));
			arguments.push_back(lower - 1);
			arguments.push_back(-largest);
		}
		if (upper < largest)
		{
			arguments.push_back(std::nextafter(upper, largest));
			arguments.push_back(upper * 3 + 1);
			arguments.push_back(largest);
		}
		// Among arguments within the bounds.
		arguments.insert(arguments.begin() + 3, TestType(1));
		arguments.insert(arguments.begin() + 7, TestType(1));

		for (const auto target : hwy::SupportedAndGeneratedTargets())
		{
			const chosen_target chosen(target);
			INFO( test.name << " on " << hwy::TargetName(target) );
			const auto results = run(
				resolve_run_function<TestType>(test.function),
				arguments
			);
			for (std::size_t i = 0; i < arguments.size(); ++i)
			{
				if (arguments[i] == TestType(1))
				{
					continue;
				}
				INFO( "argument " << arguments[i] );
				const auto expected = evaluate(test.function, arguments[i]);
				CAPTURE( results[i], expected );
				CHECK( are_same(results[i], expected) );
			}
		}
	}
}

TEMPLATE_TEST_CASE(
	"a binary run function should give what the C library gives for special "
	"values",
	"[elementary_run_functions]",
	float,
	double
)
{
	const auto function = GENERATE(
		binary_elementary_function::atan2,
		binary_elementary_function::hypot
	);

	auto values = make_special_values<TestType>();
	const auto special_count = values.size();
	values.insert(values.end(), { 1, -2, TestType(1e30) });

	std::vector<TestType> first;
	std::vector<TestType> second;
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		for (std::size_t j = 0; j < values.size(); ++j)
		{
			if (i < special_count || j < special_count)
			{
				first.push_back(values[i]);
				second.push_back(values[j]);
			}
		}
	}

	for (const auto target : hwy::SupportedAndGeneratedTargets())
	{
		const chosen_target chosen(target);
		const auto results =
			run(resolve_run_function<TestType>(function), first, second);
		for (std::size_t i = 0; i < first.size(); ++i)
		{
			INFO( hwy::TargetName(target) );
			const auto expected = evaluate(function, first[i], second[i]);
			CAPTURE( first[i], second[i], results[i], expected );
			CHECK( are_same(results[i], expected) );
		}
	}
}

TEMPLATE_TEST_CASE(
	"a run function should give an element the same bits wherever it lies "
	"and however long the run is",
	"[elementary_run_functions]",
	float,
	double
)
{
	// Longer than two vectors of any target, with elements out of the
	// bounds of most functions among them.
	std::vector<TestType> arguments;
	for (int i = 0; i < 300; ++i)
	{
		arguments.push_back(static_cast<TestType>(0.013 * i - 0.9));
	}
	arguments[17] = std::numeric_limits<TestType>::quiet_NaN();
	arguments[40] = std::numeric_limits<TestType>::infinity();
	arguments[41] = 0;
	arguments[42] = TestType(1e6);

	for (const auto target : hwy::SupportedAndGeneratedTargets())
	{
		const chosen_target chosen(target);
		for (const auto &test : make_unary_cases())
		{
			INFO( test.name << " on " << hwy::TargetName(target) );
			const auto function =
				resolve_run_function<TestType>(test.function);
			const auto whole = run(function, arguments);

			bool agree = true;
			for (std::size_t begin = 0; begin < 70; ++begin)
			{
				const auto count = (begin * 7) % 71;
				std::vector<TestType> part(count + 1, TestType(-7));
				function(part.data(), arguments.data() + begin, count);
				for (std::size_t i = 0; i < count; ++i)
				{
					agree = agree && are_same(part[i], whole[begin + i]);
				}
				agree = agree && part[count] == TestType(-7);
			}
			CHECK( agree );
		}
	}
}

TEMPLATE_TEST_CASE(
	"a run function should give an element the same bits on every thread",
	"[elementary_run_functions]",
	float,
	double
)
{
	const auto arguments = draw<TestType>(-100, 100, 500);
	const auto function =
		resolve_run_function<TestType>(unary_elementary_function::sin);
	const auto expected = run(function, arguments);

	std::vector<std::vector<TestType>> results(4);
	std::vector<std::thread> threads;
	for (auto &result : results)
	{
		threads.emplace_back(
			[&] () { result = run(function, arguments); }
		);
	}
	for (auto &thread : threads)
	{
		thread.join();
	}

	for (const auto &result : results)
	{
		CHECK( result == expected );
	}
}

TEMPLATE_TEST_CASE(
	"a sincos run function should give the results of the sine and of the "
	"cosine",
	"[elementary_run_functions]",
	float,
	double
)
{
	auto arguments = draw<TestType>(-39000, 39000, 200);
	const auto specials = make_special_values<TestType>();
	arguments.insert(arguments.begin() + 5, specials.begin(), specials.end());

	for (const auto target : hwy::SupportedAndGeneratedTargets())
	{
		const chosen_target chosen(target);
		INFO( hwy::TargetName(target) );
		const auto sines = run(
			resolve_run_function<TestType>(unary_elementary_function::sin),
			arguments
		);
		const auto cosines = run(
			resolve_run_function<TestType>(unary_elementary_function::cos),
			arguments
		);

		// The cosines go over the arguments.
		std::vector<TestType> first(arguments.size());
		auto second = arguments;
		resolve_run_function<TestType>(sincos_elementary_function())(
			first.data(),
			second.data(),
			second.data(),
			arguments.size()
		);

		CHECK(
			std::equal(
				first.begin(),
				first.end(),
				sines.begin(),
				are_same<TestType>
			)
		);
		CHECK(
			std::equal(
				second.begin(),
				second.end(),
				cosines.begin(),
				are_same<TestType>
			)
		);
	}
}

TEMPLATE_TEST_CASE(
	"a run function should write its results over its arguments",
	"[elementary_run_functions]",
	float,
	double
)
{
	const std::vector<TestType> x = {
		1, 2, 0, -3, std::numeric_limits<TestType>::quiet_NaN(), 5, 6, 7, 8,
		9, 10, 11, -12, 13, 14, 15, 16, 17, 18
	};
	std::vector<TestType> y(x.rbegin(), x.rend());

	const auto log =
		resolve_run_function<TestType>(unary_elementary_function::log);
	auto in_place = x;
	log(in_place.data(), in_place.data(), in_place.size());
	const auto apart = run(log, x);
	CHECK(
		std::equal(
			apart.begin(),
			apart.end(),
			in_place.begin(),
			are_same<TestType>
		)
	);

	const auto atan2 =
		resolve_run_function<TestType>(binary_elementary_function::atan2);
	const auto angles = run(atan2, x, y);
	atan2(y.data(), x.data(), y.data(), y.size());
	CHECK(
		std::equal(
			angles.begin(),
			angles.end(),
			y.begin(),
			are_same<TestType>
		)
	);
}
