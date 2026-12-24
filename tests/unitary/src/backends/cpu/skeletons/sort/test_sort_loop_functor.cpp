// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/sort/sort_loop_functor.hpp>

#include <backends/cpu/loops/parallel_grain.hpp>
#include <backends/cpu/numerical/branchless_ordering.hpp>
#include <backends/cpu/skeletons/sort/position_sort_entry.hpp>
#include <backends/cpu/skeletons/sort/value_sort_entry.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/scan_layout_plan.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include "../../hardware/mock/serial_pool.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <tuple>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

struct smaller_first
{
	template <typename Value>
	bool branchless(const Value &x, const Value &y) const noexcept
	{
		return exceeds_branchless(y, x);
	}
};

using value_functor =
	sort_loop_functor<smaller_first, value_sort_entry, float, float>;
using position_functor = sort_loop_functor<
	smaller_first,
	position_sort_entry,
	std::int64_t,
	float
>;
using extent_list_type = std::vector<std::size_t>;

strided_layout make_contiguous(const extent_list_type &extents)
{
	return strided_layout::make_contiguous_layout(make_span(extents));
}

scan_layout_plan make_plan(
	const strided_layout &result,
	numerical_type result_type,
	const strided_layout &source,
	std::size_t axis
)
{
	const operand_descriptor output(result, result_type, nullptr);
	const operand_descriptor input(source, numerical_type::float32, nullptr);
	return scan_layout_plan(
		make_span(&output, 1),
		make_span(&input, 1),
		axis,
		std::numeric_limits<std::size_t>::max()
	);
}

std::vector<float> sort_values(
	const extent_list_type &extents,
	std::size_t axis,
	const std::vector<float> &source,
	thread_pool &pool
)
{
	const auto layout = make_contiguous(extents);
	const value_functor functor(
		smaller_first(),
		make_plan(layout, numerical_type::float32, layout, axis)
	);
	std::vector<float> result(source.size(), -1.0F);
	functor(
		std::make_tuple(result.data()),
		std::make_tuple(source.data()),
		std::make_tuple(),
		pool
	);
	return result;
}

std::vector<std::int64_t> sort_positions(
	const extent_list_type &extents,
	std::size_t axis,
	const std::vector<float> &source,
	thread_pool &pool
)
{
	const auto layout = make_contiguous(extents);
	const position_functor functor(
		smaller_first(),
		make_plan(layout, numerical_type::int64, layout, axis)
	);
	std::vector<std::int64_t> result(source.size(), -1);
	functor(
		std::make_tuple(result.data()),
		std::make_tuple(source.data()),
		std::make_tuple(),
		pool
	);
	return result;
}

// Values with many ties.
std::vector<float> make_values(std::size_t count)
{
	std::vector<float> values(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		values[i] = static_cast<float>((i * 37 + i / 91) % 1009) - 11.0F;
	}
	return values;
}

// The positions of the elements of every line of a contiguous source along
// an axis, in increasing order, a line at a time.
std::vector<std::int64_t> locate_serially(
	const extent_list_type &extents,
	std::size_t axis,
	const std::vector<float> &source
)
{
	std::size_t stride = 1;
	for (auto i = axis + 1; i < extents.size(); ++i)
	{
		stride *= extents[i];
	}

	std::vector<std::int64_t> result(source.size());
	std::vector<std::int64_t> order(extents[axis]);
	for (std::size_t start = 0; start < source.size(); ++start)
	{
		if ((start / stride) % extents[axis] != 0)
		{
			continue;
		}

		const auto element = [&] (std::int64_t position)
		{
			return source[start + static_cast<std::size_t>(position) * stride];
		};
		std::iota(order.begin(), order.end(), std::int64_t(0));
		std::stable_sort(
			order.begin(),
			order.end(),
			[&] (std::int64_t left, std::int64_t right)
			{
				return element(left) < element(right);
			}
		);
		for (std::size_t i = 0; i < order.size(); ++i)
		{
			result[start + i * stride] = order[i];
		}
	}
	return result;
}

// The elements of a contiguous source at positions along an axis.
std::vector<float> take_serially(
	const extent_list_type &extents,
	std::size_t axis,
	const std::vector<float> &source,
	const std::vector<std::int64_t> &positions
)
{
	std::size_t stride = 1;
	for (auto i = axis + 1; i < extents.size(); ++i)
	{
		stride *= extents[i];
	}

	std::vector<float> result(source.size());
	for (std::size_t i = 0; i < source.size(); ++i)
	{
		const auto along_axis = (i / stride) % extents[axis];
		const auto start = i - along_axis * stride;
		const auto position = static_cast<std::size_t>(positions[i]);
		result[i] = source[start + position * stride];
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"sort_loop_functor should sort every line along the axis",
	"[sort_loop_functor]"
)
{
	// Two rows of four elements.
	const std::vector<float> source = { 10, 13, 11, 12, 23, 20, 9, 21 };
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	CHECK(
		sort_values({ 2, 4 }, 1, source, pool) ==
		std::vector<float>{ 10, 11, 12, 13, 9, 20, 21, 23 }
	);
	CHECK(
		sort_positions({ 2, 4 }, 1, source, pool) ==
		std::vector<std::int64_t>{ 0, 2, 3, 1, 2, 1, 3, 0 }
	);
	CHECK(
		sort_values({ 2, 4 }, 0, source, pool) ==
		std::vector<float>{ 10, 13, 9, 12, 23, 20, 11, 21 }
	);
	CHECK(
		sort_positions({ 2, 4 }, 0, source, pool) ==
		std::vector<std::int64_t>{ 0, 0, 1, 0, 1, 1, 0, 1 }
	);
}

TEST_CASE(
	"sort_loop_functor should keep the order of equal elements and put a "
	"not-a-number last",
	"[sort_loop_functor]"
)
{
	const auto nan = std::numeric_limits<float>::quiet_NaN();
	const auto infinity = std::numeric_limits<float>::infinity();
	const std::vector<float> source = {
		0.0F, nan, -0.0F, infinity, 3.0F, -nan, 0.0F, -infinity
	};

	const auto values = sort_values({ 8 }, 0, source, *get_serial_pool());
	const auto positions =
		sort_positions({ 8 }, 0, source, *get_serial_pool());

	CHECK(
		positions == std::vector<std::int64_t>{ 7, 0, 2, 6, 4, 3, 1, 5 }
	);
	CHECK( values[0] == -infinity );
	CHECK_FALSE( std::signbit(values[1]) );
	CHECK( std::signbit(values[2]) );
	CHECK_FALSE( std::signbit(values[3]) );
	CHECK( values[4] == 3.0F );
	CHECK( values[5] == infinity );
	CHECK( std::isnan(values[6]) );
	CHECK( std::isnan(values[7]) );
	CHECK_FALSE( std::signbit(values[6]) );
	CHECK( std::signbit(values[7]) );
}

TEST_CASE(
	"sort_loop_functor should sort along every axis whatever the threads",
	"[sort_loop_functor]"
)
{
	// Blocks of lines that are whole and some that are not.
	const extent_list_type extents = { 5, 37, 90 };
	const auto source = make_values(5 * 37 * 90);
	const auto axis = GENERATE(std::size_t(0), std::size_t(1), std::size_t(2));
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	const auto positions = sort_positions(extents, axis, source, pool);
	const auto values = sort_values(extents, axis, source, pool);

	const auto expected = locate_serially(extents, axis, source);
	CHECK( positions == expected );
	CHECK( values == take_serially(extents, axis, source, expected) );
}

TEST_CASE(
	"sort_loop_functor should give the same elements when the threads share "
	"a line",
	"[sort_loop_functor]"
)
{
	// Few lines, each of more than a grain of work for every thread. The
	// chunks of the threads are not a power of two in number, and their
	// last one is shorter.
	const auto line_size = get_parallel_grain_size() + 5;
	const auto line_count = GENERATE(std::size_t(1), std::size_t(3));
	const auto axis = GENERATE(std::size_t(0), std::size_t(1));
	const auto thread_count = GENERATE(2, 5, 8);
	const auto extents = axis == 0
		? extent_list_type{ line_size, line_count }
		: extent_list_type{ line_count, line_size };
	const auto source = make_values(line_size * line_count);
	thread_pool threads(static_cast<std::size_t>(thread_count));

	const auto positions = sort_positions(extents, axis, source, threads);
	const auto values = sort_values(extents, axis, source, threads);

	const auto expected = locate_serially(extents, axis, source);
	CHECK( positions == expected );
	CHECK( values == take_serially(extents, axis, source, expected) );
}

TEST_CASE(
	"sort_loop_functor should sort in place",
	"[sort_loop_functor]"
)
{
	const extent_list_type extents = { 30, 40 };
	const auto axis = GENERATE(std::size_t(0), std::size_t(1));
	const auto layout = make_contiguous(extents);
	const auto source = make_values(30 * 40);
	const value_functor functor(
		smaller_first(),
		make_plan(layout, numerical_type::float32, layout, axis)
	);
	auto elements = source;

	functor(
		std::make_tuple(elements.data()),
		std::make_tuple(static_cast<const float*>(elements.data())),
		std::make_tuple(),
		*get_serial_pool()
	);

	CHECK(
		elements ==
		take_serially(
			extents,
			axis,
			source,
			locate_serially(extents, axis, source)
		)
	);
}

TEST_CASE(
	"sort_loop_functor should follow the strides of its operands and write "
	"no other element",
	"[sort_loop_functor]"
)
{
	// The source is read backwards, every other element. The result is
	// written into every third element.
	const std::vector<float> source = { 5, -9, 1, -9, 4, -9, 2, -9, 3, -9 };
	const extent_list_type extents = { 5 };
	const std::vector<std::ptrdiff_t> source_strides = { -2 };
	const std::vector<std::ptrdiff_t> result_strides = { 3 };
	const position_functor functor(
		smaller_first(),
		make_plan(
			strided_layout::make_custom_layout(
				make_span(extents),
				make_span(result_strides),
				0
			),
			numerical_type::int64,
			strided_layout::make_custom_layout(
				make_span(extents),
				make_span(source_strides),
				8
			),
			0
		)
	);
	std::vector<std::int64_t> result(13, -1);

	functor(
		std::make_tuple(result.data()),
		std::make_tuple(source.data()),
		std::make_tuple(),
		*get_serial_pool()
	);

	CHECK(
		result ==
		std::vector<std::int64_t>{
			3, -1, -1, 1, -1, -1, 0, -1, -1, 2, -1, -1, 4
		}
	);
}

TEST_CASE(
	"sort_loop_functor should do nothing without elements",
	"[sort_loop_functor]"
)
{
	CHECK( sort_values({ 0 }, 0, {}, *get_serial_pool()).empty() );
	CHECK( sort_values({ 0, 3 }, 0, {}, *get_serial_pool()).empty() );
	CHECK( sort_values({ 0, 3 }, 1, {}, *get_serial_pool()).empty() );
}
