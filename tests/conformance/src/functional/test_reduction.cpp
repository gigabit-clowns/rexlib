// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/functional/reduction.hpp>

#include "../fixtures/reduction_verb_fixture.hpp"

#include <rexlib/core/numerical/numerical_cast.hpp>

#include <rexlib/ops/reduction/all_operation.hpp>
#include <rexlib/ops/reduction/amax_operation.hpp>
#include <rexlib/ops/reduction/amin_operation.hpp>
#include <rexlib/ops/reduction/any_operation.hpp>
#include <rexlib/ops/reduction/argmax_operation.hpp>
#include <rexlib/ops/reduction/argmin_operation.hpp>
#include <rexlib/ops/reduction/count_nonzero_operation.hpp>
#include <rexlib/ops/reduction/cumulative_sum_operation.hpp>
#include <rexlib/ops/reduction/logsumexp_operation.hpp>
#include <rexlib/ops/reduction/mean_operation.hpp>
#include <rexlib/ops/reduction/product_operation.hpp>
#include <rexlib/ops/reduction/sum_operation.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using namespace rexlib::ops;
using rexlib::test::comparison_mode;
using rexlib::test::element_value;
using rexlib::test::reduction_verb_fixture;
using Catch::Matchers::WithinULP;

namespace
{

const double not_a_number = std::numeric_limits<double>::quiet_NaN();

// The sum of the elements. The cases name small values, so that the sum is
// exact in any order and stays inside the narrowest type the operation
// admits, which is what lets the whole domain be swept from a single case.
template <typename T>
T total(const std::vector<T> &elements)
{
	T result = T();
	for (const auto &element : elements)
	{
		result = static_cast<T>(result + element);
	}
	return result;
}

// A sum of booleans saturates: it holds when an element does.
bool total(const std::vector<bool> &elements)
{
	return std::find(elements.begin(), elements.end(), true) !=
		elements.end();
}

// The product of the elements, exact for the same reason.
template <typename T>
T multiplied(const std::vector<T> &elements)
{
	T result = static_cast<T>(1);
	for (const auto &element : elements)
	{
		result = static_cast<T>(result * element);
	}
	return result;
}

// A product of booleans holds when every element does.
bool multiplied(const std::vector<bool> &elements)
{
	return std::find(elements.begin(), elements.end(), false) ==
		elements.end();
}

template <typename T>
double average(const std::vector<T> &elements)
{
	double sum = 0.0;
	for (const auto element : elements)
	{
		sum += static_cast<double>(element);
	}
	return sum / static_cast<double>(elements.size());
}

template <typename T>
std::complex<double> average(const std::vector<std::complex<T>> &elements)
{
	std::complex<double> sum;
	for (const auto &element : elements)
	{
		sum += std::complex<double>(element.real(), element.imag());
	}
	return sum / static_cast<double>(elements.size());
}

template <typename T>
bool is_set(const T &element)
{
	return element != T();
}

template <typename T>
std::int64_t count_set(const std::vector<T> &elements)
{
	std::int64_t count = 0;
	for (const auto element : elements)
	{
		count += is_set<T>(element) ? 1 : 0;
	}
	return count;
}

template <typename T>
bool any_set(const std::vector<T> &elements)
{
	return count_set(elements) != 0;
}

template <typename T>
bool all_set(const std::vector<T> &elements)
{
	return static_cast<std::size_t>(count_set(elements)) == elements.size();
}

// The largest element plus the log1p of the exponentials of the others
// relative to it, in extended precision.
template <typename T>
long double stable_logsumexp(const std::vector<T> &elements)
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

// Elements that grow by a small step.
std::vector<float> make_ramp(std::size_t length)
{
	std::vector<float> ramp(length);
	for (std::size_t i = 0; i < length; ++i)
	{
		ramp[i] = static_cast<float>(i) * 1.0e-4F;
	}
	return ramp;
}

std::vector<element_value> as_element_values(const std::vector<float> &stored)
{
	std::vector<element_value> result;
	result.reserve(stored.size());
	for (const auto element : stored)
	{
		result.emplace_back(static_cast<double>(element));
	}
	return result;
}

// Values of an array, in memory order, that are exact in every arithmetic
// type and whose partial sums do not repeat.
std::vector<element_value> make_addends(std::size_t count)
{
	std::vector<element_value> result;
	result.reserve(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		result.emplace_back(static_cast<double>((i * 37) % 101) - 50.0);
	}
	return result;
}

// The sums along an axis of a contiguous array of three axes, an element at
// a time.
template <typename T>
std::vector<T> accumulate_serially(
	const std::vector<std::size_t> &extents,
	std::size_t axis,
	const std::vector<T> &addends
)
{
	const std::vector<std::size_t> strides = {
		extents[1] * extents[2],
		extents[2],
		1
	};
	std::vector<T> result(addends);
	for (std::size_t i = 0; i < addends.size(); ++i)
	{
		const auto position = (i / strides[axis]) % extents[axis];
		if (position > 0)
		{
			result[i] =
				static_cast<T>(result[i - strides[axis]] + addends[i]);
		}
	}
	return result;
}

} // anonymous namespace

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sum adds the elements along one axis",
	"[array_reduction]"
)
{
	// The last axis is the contiguous one, so this is the orientation whose
	// reduced elements are walked contiguously.
	check_reduction<sum_operation>(
		rexlib::sum,
		{ 2 },
		false,
		{ 1, 2, 0, 3, 4 },
		[](const auto &elements) { return total(elements); }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sum adds the elements along an outer axis",
	"[array_reduction]"
)
{
	// The surviving axes are the contiguous ones here, which is the other
	// orientation of the loop and the one a naive per-output pass gets wrong.
	check_reduction<sum_operation>(
		rexlib::sum,
		{ 0 },
		false,
		{ 1, 2, 0, 3, 4 },
		[](const auto &elements) { return total(elements); }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sum adds the elements along several axes at once",
	"[array_reduction]"
)
{
	check_reduction<sum_operation>(
		rexlib::sum,
		{ 0, 2 },
		false,
		{ 1, 2, 0, 3, 4 },
		[](const auto &elements) { return total(elements); }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sum adds every element when every axis is reduced",
	"[array_reduction]"
)
{
	// Leaves an output of rank zero, which is the shape the surviving space
	// collapses to.
	check_reduction<sum_operation>(
		rexlib::sum,
		{ 0, 1, 2 },
		false,
		{ 1, 2, 0, 3, 4 },
		[](const auto &elements) { return total(elements); }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sum leaves the array alone when no axis is reduced",
	"[array_reduction]"
)
{
	// An empty axis list is not a request to reduce everything, so this is a
	// copy rather than a total.
	check_reduction<sum_operation>(
		rexlib::sum,
		{},
		false,
		{ 1, 2, 0, 3, 4 },
		[](const auto &elements) { return total(elements); }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sum keeps the reduced axes at one when asked to",
	"[array_reduction]"
)
{
	check_reduction<sum_operation>(
		rexlib::sum,
		{ 1 },
		true,
		{ 1, 2, 0, 3, 4 },
		[](const auto &elements) { return total(elements); }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"product multiplies the elements along an axis",
	"[array_reduction]"
)
{
	check_reduction<product_operation>(
		rexlib::product,
		{ 1 },
		false,
		{ 1, 2, 1, 3, 1 },
		[](const auto &elements) { return multiplied(elements); }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"amax and amin carry a constant array through unchanged",
	"[array_reduction]"
)
{
	// Every element being equal, this pins the typing and the shape rather
	// than the choice itself, which the cases below make.
	check_reduction<amax_operation>(
		rexlib::amax,
		{ 0, 2 },
		false,
		{ 2 },
		[](const auto &elements) { return elements.front(); }
	);
	check_reduction<amin_operation>(
		rexlib::amin,
		{ 0, 2 },
		false,
		{ 2 },
		[](const auto &elements) { return elements.front(); }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"product multiplies elements that differ",
	"[array_reduction]"
)
{
	// Two rows of three, reduced along the rows.
	const std::vector<std::size_t> extents = { 2, 3 };
	const std::vector<element_value> values = { 1, 2, 3, 4, 5, 6 };
	auto operand = make_sequence_operand<float32_t>(extents, values);
	const const_array_ref operand_ref = operand;

	const std::vector<std::ptrdiff_t> axes = { 0 };
	const auto result = rexlib::product(
		operand_ref, make_span(axes), false, context, nullptr
	);

	check_values<float32_t>(result, { 3 }, { 4, 10, 18 });
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"amax takes the largest element and amin the smallest",
	"[array_reduction]"
)
{
	const std::vector<std::size_t> extents = { 2, 3 };
	const std::vector<element_value> values = { 5, 1, 9, 3, 7, 2 };
	auto operand = make_sequence_operand<float32_t>(extents, values);
	const const_array_ref operand_ref = operand;

	SECTION( "along the axis the elements are strided over" )
	{
		const std::vector<std::ptrdiff_t> axes = { 0 };
		check_values<float32_t>(
			rexlib::amax(operand_ref, make_span(axes), false, context, nullptr),
			{ 3 },
			{ 5, 7, 9 }
		);
		check_values<float32_t>(
			rexlib::amin(operand_ref, make_span(axes), false, context, nullptr),
			{ 3 },
			{ 3, 1, 2 }
		);
	}

	SECTION( "along the axis the elements are contiguous over" )
	{
		const std::vector<std::ptrdiff_t> axes = { 1 };
		check_values<float32_t>(
			rexlib::amax(operand_ref, make_span(axes), false, context, nullptr),
			{ 2 },
			{ 9, 7 }
		);
		check_values<float32_t>(
			rexlib::amin(operand_ref, make_span(axes), false, context, nullptr),
			{ 2 },
			{ 1, 2 }
		);
	}
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"amax and amin propagate an unordered element",
	"[array_reduction]"
)
{
	// std::max would propagate it only from one side, leaving the answer
	// dependent on where in the array it fell.
	const std::vector<std::size_t> extents = { 3 };
	const std::vector<std::ptrdiff_t> axes = { 0 };

	const auto values = GENERATE(
		std::vector<element_value>{ not_a_number, 1, 2 },
		std::vector<element_value>{ 1, not_a_number, 2 },
		std::vector<element_value>{ 1, 2, not_a_number }
	);

	auto operand = make_sequence_operand<float32_t>(extents, values);
	const const_array_ref operand_ref = operand;

	const auto largest =
		rexlib::amax(operand_ref, make_span(axes), false, context, nullptr);
	const auto smallest =
		rexlib::amin(operand_ref, make_span(axes), false, context, nullptr);

	CHECK( std::isnan(download<float32_t>(largest).front()) );
	CHECK( std::isnan(download<float32_t>(smallest).front()) );
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"amax and amin reject a reduction over no elements",
	"[array_reduction]"
)
{
	// There is no largest element of nothing, and the lowest representable
	// value would be an invention rather than an answer. NumPy refuses the
	// same way.
	auto operand = make_sequence_operand<float32_t>({ 0, 3 }, {});
	const const_array_ref operand_ref = operand;
	const std::vector<std::ptrdiff_t> axes = { 0 };

	CHECK_THROWS_AS(
		rexlib::amax(operand_ref, make_span(axes), false, context, nullptr),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		rexlib::amin(operand_ref, make_span(axes), false, context, nullptr),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sum answers a reduction over no elements with zero",
	"[array_reduction]"
)
{
	// An empty sum has an answer where an empty extremum does not, which is
	// the whole of the difference between a fold with a neutral element and
	// one without.
	auto operand = make_sequence_operand<float32_t>({ 0, 3 }, {});
	const const_array_ref operand_ref = operand;
	const std::vector<std::ptrdiff_t> axes = { 0 };

	check_values<float32_t>(
		rexlib::sum(operand_ref, make_span(axes), false, context, nullptr),
		{ 3 },
		{ 0, 0, 0 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"mean averages the elements along an axis",
	"[array_reduction]"
)
{
	check_reduction<mean_operation>(
		rexlib::mean,
		{ 1 },
		false,
		{ 1, 2, 4, 3, 5 },
		[](const auto &elements) { return average(elements); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"mean divides the total by the number of elements",
	"[array_reduction]"
)
{
	const std::vector<std::size_t> extents = { 2, 3 };
	const std::vector<element_value> values = { 1, 2, 3, 4, 5, 6 };
	auto operand = make_sequence_operand<float32_t>(extents, values);
	const const_array_ref operand_ref = operand;

	const std::vector<std::ptrdiff_t> axes = { 1 };
	check_values<float32_t>(
		rexlib::mean(operand_ref, make_span(axes), false, context, nullptr),
		{ 2 },
		{ 2, 5 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"mean of an integer array answers in an inexact type",
	"[array_reduction]"
)
{
	// The rule asks for the inexact counterpart of the operand type, so an
	// average that is not a whole number survives rather than truncating.
	auto operand = make_sequence_operand<int32_t>({ 2 }, { 1, 2 });
	const const_array_ref operand_ref = operand;

	const std::vector<std::ptrdiff_t> axes = { 0 };
	check_values<float64_t>(
		rexlib::mean(operand_ref, make_span(axes), false, context, nullptr),
		{},
		{ 1.5 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"count_nonzero counts the elements that are set",
	"[array_reduction]"
)
{
	check_reduction<count_nonzero_operation>(
		rexlib::count_nonzero,
		{ 0 },
		false,
		{ 1, 2, 0, 3, 0 },
		[](const auto &elements) { return count_set(elements); }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"count_nonzero answers with zero for elements that are not set",
	"[array_reduction]"
)
{
	check_reduction<count_nonzero_operation>(
		rexlib::count_nonzero,
		{ 0 },
		false,
		{ 0, -0.0 },
		[](const auto &elements) { return count_set(elements); }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"count_nonzero counts a mixture",
	"[array_reduction]"
)
{
	auto operand = make_sequence_operand<float32_t>(
		{ 2, 3 },
		{0, 1, 2, 3, 0, 0}
	);
	const const_array_ref operand_ref = operand;

	const std::vector<std::ptrdiff_t> axes = { 1 };
	check_values<int64_t>(
		rexlib::count_nonzero(
			operand_ref, make_span(axes), false, context, nullptr
		),
		{ 2 },
		{ 2, 1 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"any holds when an element is set and all when every one is",
	"[array_reduction]"
)
{
	// Some lines along the last axis hold the set element and others do
	// not; some hold the unset element and others do not.
	check_reduction<any_operation>(
		rexlib::any,
		{ 2 },
		false,
		{ 0, 0, 1, 0, 0, 0, 0 },
		[](const auto &elements) { return any_set(elements); }
	);
	check_reduction<all_operation>(
		rexlib::all,
		{ 2 },
		false,
		{ 1, 2, 3, 0, 4, 5, 6 },
		[](const auto &elements) { return all_set(elements); }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"any fails and all fails when no element is set",
	"[array_reduction]"
)
{
	check_reduction<any_operation>(
		rexlib::any,
		{ 2 },
		false,
		{ 0, -0.0 },
		[](const auto &elements) { return any_set(elements); }
	);
	check_reduction<all_operation>(
		rexlib::all,
		{ 2 },
		false,
		{ 0, -0.0 },
		[](const auto &elements) { return all_set(elements); }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"any and all separate on a mixture",
	"[array_reduction]"
)
{
	// The only case that tells the two apart, both answering the same way
	// when every element agrees.
	auto operand = make_sequence_operand<float32_t>(
		{ 2, 3 },
		{0, 1, 2, 3, 4, 5}
	);
	const const_array_ref operand_ref = operand;

	const std::vector<std::ptrdiff_t> axes = { 1 };
	check_values<bool>(
		rexlib::any(operand_ref, make_span(axes), false, context, nullptr),
		{ 2 },
		{ 1, 1 }
	);
	check_values<bool>(
		rexlib::all(operand_ref, make_span(axes), false, context, nullptr),
		{ 2 },
		{ 0, 1 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"any and all answer a reduction over no elements with their identity",
	"[array_reduction]"
)
{
	// A disjunction of nothing holds of nothing and a conjunction of nothing
	// holds of everything, which is what keeps them associative.
	auto operand = make_sequence_operand<float32_t>({ 0, 3 }, {});
	const const_array_ref operand_ref = operand;
	const std::vector<std::ptrdiff_t> axes = { 0 };

	check_values<bool>(
		rexlib::any(operand_ref, make_span(axes), false, context, nullptr),
		{ 3 },
		{ 0, 0, 0 }
	);
	check_values<bool>(
		rexlib::all(operand_ref, make_span(axes), false, context, nullptr),
		{ 3 },
		{ 1, 1, 1 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"mean answers a reduction over no elements with a not-a-number",
	"[array_reduction]"
)
{
	// A total of nothing divided by nothing. The result type is inexact by
	// the operation's own rule, so it can hold that answer, and NumPy gives
	// the same one.
	auto operand = make_sequence_operand<float32_t>({ 0, 3 }, {});
	const const_array_ref operand_ref = operand;
	const std::vector<std::ptrdiff_t> axes = { 0 };

	const auto result =
		rexlib::mean(operand_ref, make_span(axes), false, context, nullptr);

	for (const auto value : download<float32_t>(result))
	{
		CHECK( std::isnan(value) );
	}
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"argmax and argmin answer with the first place of a constant array",
	"[array_reduction]"
)
{
	// Every element being equal, both report the first, which is what pins
	// that a tie keeps the earliest place rather than the latest.
	check_reduction<argmax_operation>(
		rexlib::argmax,
		{ 1 },
		false,
		{ 2 },
		[](const auto &) { return 0; }
	);
	check_reduction<argmin_operation>(
		rexlib::argmin,
		{ 1 },
		false,
		{ 2 },
		[](const auto &) { return 0; }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"argmax and argmin locate the extremum along an axis",
	"[array_reduction]"
)
{
	const std::vector<std::size_t> extents = { 2, 3 };
	const std::vector<element_value> values = { 5, 1, 9, 3, 7, 2 };
	auto operand = make_sequence_operand<float32_t>(extents, values);
	const const_array_ref operand_ref = operand;

	SECTION( "along the axis the elements are strided over" )
	{
		const std::vector<std::ptrdiff_t> axes = { 0 };
		check_values<int64_t>(
			rexlib::argmax(
				operand_ref,
				make_span(axes),
				false,
				context,
				nullptr
			),
			{ 3 },
			{ 0, 1, 0 }
		);
		check_values<int64_t>(
			rexlib::argmin(
				operand_ref,
				make_span(axes),
				false,
				context,
				nullptr
			),
			{ 3 },
			{ 1, 0, 1 }
		);
	}

	SECTION( "along the axis the elements are contiguous over" )
	{
		const std::vector<std::ptrdiff_t> axes = { 1 };
		check_values<int64_t>(
			rexlib::argmax(
				operand_ref,
				make_span(axes),
				false,
				context,
				nullptr
			),
			{ 2 },
			{ 2, 1 }
		);
		check_values<int64_t>(
			rexlib::argmin(
				operand_ref,
				make_span(axes),
				false,
				context,
				nullptr
			),
			{ 2 },
			{ 1, 2 }
		);
	}
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"argmax counts positions with the last reduced axis running fastest",
	"[array_reduction]"
)
{
	// Reducing several axes at once leaves the answer to say where in the
	// reduced space the element was, and that space is counted the way an
	// array of the reduced extents is laid out, whatever order the axes
	// would be walked in for locality.
	const std::vector<std::size_t> extents = { 2, 3 };
	const std::vector<element_value> values = { 1, 2, 3, 4, 9, 5 };
	auto operand = make_sequence_operand<float32_t>(extents, values);
	const const_array_ref operand_ref = operand;

	const std::vector<std::ptrdiff_t> axes = { 0, 1 };
	check_values<int64_t>(
		rexlib::argmax(operand_ref, make_span(axes), false, context, nullptr),
		{},
		{ 4 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"argmax and argmin locate a not-a-number wherever it sits",
	"[array_reduction]"
)
{
	// The same rule amax and amin take an extremum by: a not-a-number wins
	// against any number, from either side. NumPy's argmax answers with its
	// place rather than skipping over it, which nanargmax is for.
	const std::vector<std::size_t> extents = { 4 };
	const std::vector<element_value> values = {
		1, not_a_number, 3, 2
	};
	auto operand = make_sequence_operand<float32_t>(extents, values);
	const const_array_ref operand_ref = operand;

	const std::vector<std::ptrdiff_t> axes = { 0 };
	check_values<int64_t>(
		rexlib::argmax(operand_ref, make_span(axes), false, context, nullptr),
		{},
		{ 1 }
	);
	check_values<int64_t>(
		rexlib::argmin(operand_ref, make_span(axes), false, context, nullptr),
		{},
		{ 1 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"argmax and argmin keep the first of several not-a-numbers",
	"[array_reduction]"
)
{
	// Nothing displaces one already held, so a later one does not take its
	// place, the same way a tie keeps the first place it was seen.
	const std::vector<std::size_t> extents = { 4 };
	const std::vector<element_value> values = {
		5, not_a_number, 7, not_a_number
	};
	auto operand = make_sequence_operand<float32_t>(extents, values);
	const const_array_ref operand_ref = operand;

	const std::vector<std::ptrdiff_t> axes = { 0 };
	check_values<int64_t>(
		rexlib::argmax(operand_ref, make_span(axes), false, context, nullptr),
		{},
		{ 1 }
	);
	check_values<int64_t>(
		rexlib::argmin(operand_ref, make_span(axes), false, context, nullptr),
		{},
		{ 1 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"argmax and argmin reject a reduction over no elements",
	"[array_reduction]"
)
{
	auto operand = make_sequence_operand<float32_t>({ 0, 3 }, {});
	const const_array_ref operand_ref = operand;
	const std::vector<std::ptrdiff_t> axes = { 0 };

	CHECK_THROWS_AS(
		rexlib::argmax(operand_ref, make_span(axes), false, context, nullptr),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		rexlib::argmin(operand_ref, make_span(axes), false, context, nullptr),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"argmax counts positions across axes that are not adjacent",
	"[array_reduction]"
)
{
	// Reducing the first and last axes of a rank three array leaves a
	// reduced space of two axes that were never neighbours, so the index
	// cannot fall out of the layout by accident.
	const std::vector<std::size_t> extents = { 2, 2, 3 };
	std::vector<element_value> values(12, element_value(0.0));
	values[1 * 6 + 1 * 3 + 2] = element_value(9.0);  // (1, 1, 2)
	auto operand = make_sequence_operand<float32_t>(extents, values);
	const const_array_ref operand_ref = operand;

	// The reduced space is (axis 0, axis 2), of extents 2 and 3, so the
	// element at (1, 2) of it counts as 1 * 3 + 2. The other output sees
	// nothing but zeros and answers with the first of them.
	const std::vector<std::ptrdiff_t> axes = { 0, 2 };
	check_values<int64_t>(
		rexlib::argmax(operand_ref, make_span(axes), false, context, nullptr),
		{ 2 },
		{ 0, 5 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"argmax and argmin resolve a tie to the smallest index when the reduced "
	"space is walked out of index order",
	"[array_reduction]"
)
{
	// A transposed 3x4x5 array is walked with its first axis innermost, while
	// its index counts with the last one fastest. Element (a, b, c) of the
	// view sits at a + 5b + 20c in memory and has the index 12a + 3b + c.
	std::vector<element_value> values(60, element_value(0));

	// Equal maxima at (1, 0, 0), index 12 and walked second, and at (0, 0, 1),
	// index 1 and walked twentieth.
	values[1] = element_value(9);
	values[20] = element_value(9);

	// Equal minima at (2, 0, 0), index 24 and walked third, and at (0, 1, 0),
	// index 3 and walked sixth.
	values[2] = element_value(-9);
	values[5] = element_value(-9);

	auto operand = make_sequence_operand<float32_t>({ 3, 4, 5 }, values);
	const array transposed(
		operand.share_storage(),
		array_descriptor(
			operand.get_descriptor().get_layout().transpose(),
			operand.get_descriptor().get_data_type()
		)
	);
	const const_array_ref operand_ref = transposed;

	const std::vector<std::ptrdiff_t> axes = { 0, 1, 2 };
	check_values<int64_t>(
		rexlib::argmax(operand_ref, make_span(axes), false, context, nullptr),
		{},
		{ 1 }
	);
	check_values<int64_t>(
		rexlib::argmin(operand_ref, make_span(axes), false, context, nullptr),
		{},
		{ 3 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"logsumexp of equal elements adds the logarithm of their count",
	"[array_reduction]"
)
{
	const auto reference = [](const auto &elements)
	{
		const auto x = elements.front();
		return static_cast<decltype(x)>(
			static_cast<double>(x) +
			std::log(static_cast<double>(elements.size()))
		);
	};

	check_reduction<logsumexp_operation>(
		rexlib::logsumexp,
		{ 2 },
		false,
		{ 2 },
		reference,
		comparison_mode::approximate
	);
	check_reduction<logsumexp_operation>(
		rexlib::logsumexp,
		{ 0, 2 },
		true,
		{ -3 },
		reference,
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"logsumexp agrees with the stable form along each axis",
	"[array_reduction]"
)
{
	const std::vector<std::size_t> extents = { 2, 3 };
	const std::vector<element_value> values =
		{ 1.0, -2.0, 3.5, 0.25, 3.5, -7.0 };
	auto operand = make_sequence_operand<float32_t>(extents, values);
	const const_array_ref operand_ref = operand;

	const std::vector<std::ptrdiff_t> outer = { 0 };
	const auto columns = download<float32_t>(
		rexlib::logsumexp(operand_ref, make_span(outer), false, context)
	);
	CHECK_THAT(
		columns[0],
		WithinULP(
			static_cast<float>(stable_logsumexp<float>({ 1.0F, 0.25F })),
			2
		)
	);
	CHECK_THAT(
		columns[1],
		WithinULP(
			static_cast<float>(stable_logsumexp<float>({ -2.0F, 3.5F })),
			2
		)
	);
	CHECK_THAT(
		columns[2],
		WithinULP(
			static_cast<float>(stable_logsumexp<float>({ 3.5F, -7.0F })),
			2
		)
	);

	const std::vector<std::ptrdiff_t> inner = { 1 };
	const auto rows = download<float32_t>(
		rexlib::logsumexp(operand_ref, make_span(inner), false, context)
	);
	CHECK_THAT(
		rows[0],
		WithinULP(
			static_cast<float>(
				stable_logsumexp<float>({ 1.0F, -2.0F, 3.5F })
			),
			2
		)
	);
	CHECK_THAT(
		rows[1],
		WithinULP(
			static_cast<float>(
				stable_logsumexp<float>({ 0.25F, 3.5F, -7.0F })
			),
			2
		)
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"logsumexp reduces every axis, keeps the reduced ones and writes into "
	"an output",
	"[array_reduction]"
)
{
	const std::vector<std::size_t> extents = { 2, 3 };
	const std::vector<element_value> values =
		{ 1.0, -2.0, 3.5, 0.25, 3.5, -7.0 };
	auto operand = make_sequence_operand<float64_t>(extents, values);
	const const_array_ref operand_ref = operand;
	const auto expected = static_cast<double>(
		stable_logsumexp<double>({ 1.0, -2.0, 3.5, 0.25, 3.5, -7.0 })
	);

	const auto whole = rexlib::logsumexp(operand_ref, context);
	CHECK(
		whole.get_descriptor() ==
		make_descriptor({}, numerical_type::float64)
	);
	CHECK_THAT( download<float64_t>(whole)[0], WithinULP(expected, 4) );

	const std::vector<std::ptrdiff_t> axes = { -2, -1 };
	const auto kept =
		rexlib::logsumexp(operand_ref, make_span(axes), true, context);
	CHECK(
		kept.get_descriptor() ==
		make_descriptor({ 1, 1 }, numerical_type::float64)
	);
	CHECK_THAT( download<float64_t>(kept)[0], WithinULP(expected, 4) );

	auto output = make_operand<float64_t>({}, element_value(0));
	rexlib::logsumexp(operand_ref, context, &output);
	CHECK_THAT( download<float64_t>(output)[0], WithinULP(expected, 4) );
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"logsumexp reduces a transposed view",
	"[array_reduction]"
)
{
	const std::vector<element_value> values =
		{ 1.0, -2.0, 3.5, 0.25, 3.5, -7.0 };
	auto operand = make_sequence_operand<float32_t>({ 2, 3 }, values);
	const array transposed(
		operand.share_storage(),
		array_descriptor(
			operand.get_descriptor().get_layout().transpose(),
			operand.get_descriptor().get_data_type()
		)
	);
	const const_array_ref operand_ref = transposed;

	const std::vector<std::ptrdiff_t> axes = { 0 };
	const auto rows = download<float32_t>(
		rexlib::logsumexp(operand_ref, make_span(axes), false, context)
	);

	CHECK_THAT(
		rows[0],
		WithinULP(
			static_cast<float>(
				stable_logsumexp<float>({ 1.0F, -2.0F, 3.5F })
			),
			2
		)
	);
	CHECK_THAT(
		rows[1],
		WithinULP(
			static_cast<float>(
				stable_logsumexp<float>({ 0.25F, 3.5F, -7.0F })
			),
			2
		)
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"logsumexp does not overflow where the exponentials do",
	"[array_reduction]"
)
{
	const auto largest = static_cast<double>(
		std::numeric_limits<float>::max()
	);
	const std::vector<element_value> values = {
		99998.0, 100000.0, 99999.0,
		-100001.0, -100000.0, -100002.0,
		largest, largest, -largest,
		-largest, -largest, -largest
	};
	auto operand = make_sequence_operand<float32_t>({ 4, 3 }, values);
	const const_array_ref operand_ref = operand;

	const std::vector<std::ptrdiff_t> axes = { 1 };
	const auto rows = download<float32_t>(
		rexlib::logsumexp(operand_ref, make_span(axes), false, context)
	);

	CHECK_THAT(
		rows[0],
		WithinULP(
			static_cast<float>(
				stable_logsumexp<float>({ 99998.0F, 100000.0F, 99999.0F })
			),
			2
		)
	);
	CHECK_THAT(
		rows[1],
		WithinULP(
			static_cast<float>(
				stable_logsumexp<float>(
					{ -100001.0F, -100000.0F, -100002.0F }
				)
			),
			2
		)
	);
	CHECK( rows[2] == std::numeric_limits<float>::max() );
	CHECK( rows[3] == -std::numeric_limits<float>::max() );
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"logsumexp handles elements that are infinite or not a number",
	"[array_reduction]"
)
{
	const auto highest = std::numeric_limits<double>::infinity();
	const std::vector<element_value> values = {
		-highest, 1.0, 2.0,
		-highest, -highest, -highest,
		highest, 1.0, -highest,
		highest, highest, 1.0,
		not_a_number, 1.0, 2.0,
		1.0, highest, not_a_number
	};
	auto operand = make_sequence_operand<float32_t>({ 6, 3 }, values);
	const const_array_ref operand_ref = operand;

	const std::vector<std::ptrdiff_t> axes = { 1 };
	const auto rows = download<float32_t>(
		rexlib::logsumexp(operand_ref, make_span(axes), false, context)
	);

	CHECK_THAT(
		rows[0],
		WithinULP(
			static_cast<float>(stable_logsumexp<float>({ 1.0F, 2.0F })),
			2
		)
	);
	CHECK( rows[1] == -std::numeric_limits<float>::infinity() );
	CHECK( rows[2] == std::numeric_limits<float>::infinity() );
	CHECK( rows[3] == std::numeric_limits<float>::infinity() );
	CHECK( std::isnan(rows[4]) );
	CHECK( std::isnan(rows[5]) );
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"logsumexp answers a reduction over no elements with -inf",
	"[array_reduction]"
)
{
	auto operand = make_sequence_operand<float32_t>({ 0, 3 }, {});
	const const_array_ref operand_ref = operand;
	const std::vector<std::ptrdiff_t> axes = { 0 };

	const auto result =
		rexlib::logsumexp(operand_ref, make_span(axes), false, context);

	for (const auto value : download<float32_t>(result))
	{
		CHECK( value == -std::numeric_limits<float>::infinity() );
	}
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"logsumexp counts equal elements beyond the precision of their type",
	"[array_reduction]"
)
{
	// A sum of ones in float16 stops growing at 2^11.
	auto operand = make_operand<float16_t>({ 5000 }, element_value(1.5));
	const const_array_ref operand_ref = operand;

	const auto result = rexlib::logsumexp(operand_ref, context);

	const auto expected = float16_t(
		static_cast<float>(1.5 + std::log(5000.0))
	);
	CHECK( download<float16_t>(result)[0] == expected );
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"logsumexp stays accurate over many elements along either axis",
	"[array_reduction]"
)
{
	// The elements ascend in memory order, so a fold along the rows rescales
	// its sum at every element.
	const std::size_t row_count = 400;
	const std::size_t column_count = 250;
	const auto ramp = make_ramp(row_count * column_count);
	auto operand = make_sequence_operand<float32_t>(
		{ row_count, column_count },
		as_element_values(ramp)
	);
	const const_array_ref operand_ref = operand;

	const auto whole = rexlib::logsumexp(operand_ref, context);
	CHECK_THAT(
		download<float32_t>(whole)[0],
		WithinULP(static_cast<float>(stable_logsumexp(ramp)), 2)
	);

	const std::vector<std::ptrdiff_t> inner = { 1 };
	const auto rows = download<float32_t>(
		rexlib::logsumexp(operand_ref, make_span(inner), false, context)
	);
	for (std::size_t i = 0; i < row_count; ++i)
	{
		const std::vector<float> row(
			ramp.begin() + i * column_count,
			ramp.begin() + (i + 1) * column_count
		);
		INFO( "row " << i );
		CHECK_THAT(
			rows[i],
			WithinULP(static_cast<float>(stable_logsumexp(row)), 2)
		);
	}

	const std::vector<std::ptrdiff_t> outer = { 0 };
	const auto columns = download<float32_t>(
		rexlib::logsumexp(operand_ref, make_span(outer), false, context)
	);
	for (std::size_t j = 0; j < column_count; ++j)
	{
		std::vector<float> column(row_count);
		for (std::size_t i = 0; i < row_count; ++i)
		{
			column[i] = ramp[i * column_count + j];
		}
		INFO( "column " << j );
		CHECK_THAT(
			columns[j],
			WithinULP(static_cast<float>(stable_logsumexp(column)), 2)
		);
	}
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"cumulative_sum adds, along each axis, the elements up to each one",
	"[array_reduction]"
)
{
	// Along the last axis the lines are added one by one. Along the others
	// the elements across the more local axes are added together.
	const std::vector<std::size_t> extents = { 4, 3, 128 };
	const std::size_t count = 4 * 3 * 128;
	const auto axis = GENERATE(0, 1, 2);
	const auto check = [this, &extents, count, axis] (auto zero)
	{
		using element_type = decltype(zero);
		const auto operand = make_sequence_operand<element_type>(
			extents,
			make_addends(count)
		);

		const auto result = rexlib::cumulative_sum(operand, axis, context);

		CHECK( result.get_descriptor() == operand.get_descriptor() );
		CHECK(
			download<element_type>(result) ==
			accumulate_serially(
				extents,
				static_cast<std::size_t>(axis),
				download<element_type>(operand)
			)
		);
	};

	check(float32_t());
	check(float64_t());
	check(std::int32_t());
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"cumulative_sum counts a negative axis from the end",
	"[array_reduction]"
)
{
	const auto operand = make_sequence_operand<float32_t>(
		{ 2, 3 },
		{ 1.0, 2.0, 4.0, 8.0, 16.0, 32.0 }
	);

	check_values<float32_t>(
		rexlib::cumulative_sum(operand, -1, context),
		{ 2, 3 },
		{ 1.0, 3.0, 7.0, 8.0, 24.0, 56.0 }
	);
	check_values<float32_t>(
		rexlib::cumulative_sum(operand, -2, context),
		{ 2, 3 },
		{ 1.0, 2.0, 4.0, 9.0, 18.0, 36.0 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"cumulative_sum adds in the element type",
	"[array_reduction]"
)
{
	SECTION( "integers wrap" )
	{
		const auto operand =
			make_sequence_operand<std::uint8_t>({ 3 }, { 200, 100, 100 });

		check_values<std::uint8_t>(
			rexlib::cumulative_sum(operand, 0, context),
			{ 3 },
			{ 200, 44, 144 }
		);
	}

	SECTION( "booleans stay true from the first one that is" )
	{
		const auto operand =
			make_sequence_operand<bool>({ 4 }, { 0, 1, 0, 0 });

		check_values<bool>(
			rexlib::cumulative_sum(operand, 0, context),
			{ 4 },
			{ 0, 1, 1, 1 }
		);
	}

	SECTION( "half precision keeps the partial sums it holds" )
	{
		// Half precision holds every other integer from 2048 on, so every
		// partial sum of these, in any order, is exact.
		const auto operand = make_sequence_operand<float16_t>(
			{ 4 },
			{ 2048.0, 2.0, 2.0, 2.0 }
		);

		check_values<float16_t>(
			rexlib::cumulative_sum(operand, 0, context),
			{ 4 },
			{ 2048.0, 2050.0, 2052.0, 2054.0 }
		);
	}
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"cumulative_sum of a transposed view follows its axes",
	"[array_reduction]"
)
{
	auto operand = make_sequence_operand<float32_t>(
		{ 2, 3 },
		{ 1.0, 2.0, 4.0, 8.0, 16.0, 32.0 }
	);
	const array transposed(
		operand.share_storage(),
		array_descriptor(
			operand.get_descriptor().get_layout().transpose(),
			operand.get_descriptor().get_data_type()
		)
	);

	// The view has three rows of two elements: 1 8, 2 16 and 4 32.
	check_values<float32_t>(
		rexlib::cumulative_sum(transposed, 1, context),
		{ 3, 2 },
		{ 1.0, 9.0, 2.0, 18.0, 4.0, 36.0 }
	);
	check_values<float32_t>(
		rexlib::cumulative_sum(transposed, 0, context),
		{ 3, 2 },
		{ 1.0, 8.0, 3.0, 24.0, 7.0, 56.0 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"cumulative_sum writes over its input",
	"[array_reduction]"
)
{
	const std::vector<std::size_t> extents = { 4, 3, 128 };
	const std::size_t count = 4 * 3 * 128;
	const auto axis = GENERATE(0, 1, 2);
	auto operand =
		make_sequence_operand<float32_t>(extents, make_addends(count));
	const auto addends = download<float32_t>(operand);

	rexlib::cumulative_sum(operand, axis, context, &operand);

	CHECK(
		download<float32_t>(operand) ==
		accumulate_serially(
			extents,
			static_cast<std::size_t>(axis),
			addends
		)
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"cumulative_sum of an array without elements has none",
	"[array_reduction]"
)
{
	const auto operand = make_sequence_operand<float32_t>({ 3, 0 }, {});

	const auto along_empty = rexlib::cumulative_sum(operand, 1, context);
	const auto across_empty = rexlib::cumulative_sum(operand, 0, context);

	CHECK( along_empty.get_descriptor() == operand.get_descriptor() );
	CHECK( across_empty.get_descriptor() == operand.get_descriptor() );
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"cumulative_sum rejects an axis its operand does not have",
	"[array_reduction]"
)
{
	const auto operand =
		make_sequence_operand<float32_t>({ 2 }, { 1.0, 2.0 });

	CHECK_THROWS_AS(
		rexlib::cumulative_sum(operand, 1, context),
		std::out_of_range
	);
}
