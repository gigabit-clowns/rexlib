// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/top_selection/top_selection_loop_functor.hpp>

#include <backends/cpu/loops/parallel_grain.hpp>
#include <backends/cpu/numerical/branchless_ordering.hpp>
#include <backends/cpu/skeletons/scan/scan_layout_plan.hpp>

#include <rexlib/backends/portable/numerical/ordering.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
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

const float not_a_number = std::numeric_limits<float>::quiet_NaN();

struct larger_first
{
	template <typename Value>
	bool operator()(const Value &x, const Value &y) const noexcept
	{
		return portable::exceeds(x, y);
	}

	template <typename Value>
	bool branchless(const Value &x, const Value &y) const noexcept
	{
		return exceeds_branchless(x, y);
	}
};

using largest_functor = top_selection_loop_functor<larger_first, float>;
using extent_list_type = std::vector<std::size_t>;
using selection_type =
	std::pair<std::vector<float>, std::vector<std::int64_t>>;

operand_descriptor describe(
	const strided_layout &layout,
	numerical_type type = numerical_type::float32
)
{
	return operand_descriptor(layout, type, nullptr);
}

strided_layout make_contiguous(const extent_list_type &extents)
{
	return strided_layout::make_contiguous_layout(make_span(extents));
}

std::size_t count_elements(const extent_list_type &extents)
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}
	return result;
}

// Select the largest elements of a source along an axis into contiguous
// results. The source has the extents given and the layout given.
selection_type select_largest(
	const strided_layout &source_layout,
	extent_list_type extents,
	std::size_t axis,
	std::size_t kept_count,
	std::size_t minimum_slab_count,
	const float *source,
	thread_pool &pool,
	std::size_t minimum_block_count = 1
)
{
	extents[axis] = kept_count;
	const std::vector<operand_descriptor> outputs = {
		describe(make_contiguous(extents)),
		describe(make_contiguous(extents), numerical_type::int64)
	};
	const auto input = describe(source_layout);
	scan_layout_plan plan(
		make_span(outputs),
		make_span(&input, 1),
		axis,
		minimum_slab_count
	);

	selection_type result;
	result.first.assign(count_elements(extents), -1.0F);
	result.second.assign(count_elements(extents), -1);
	const largest_functor functor(
		larger_first(),
		std::move(plan),
		minimum_block_count
	);
	functor(
		std::make_tuple(result.first.data(), result.second.data()),
		std::make_tuple(source),
		std::make_tuple(),
		pool
	);
	return result;
}

// Select the largest elements of a contiguous source along an axis.
selection_type select_largest(
	const extent_list_type &extents,
	std::size_t axis,
	std::size_t kept_count,
	std::size_t minimum_slab_count,
	const std::vector<float> &source,
	thread_pool &pool,
	std::size_t minimum_block_count = 1
)
{
	return select_largest(
		make_contiguous(extents),
		extents,
		axis,
		kept_count,
		minimum_slab_count,
		source.data(),
		pool,
		minimum_block_count
	);
}

// Values with many ties.
std::vector<float> make_values(std::size_t count)
{
	std::vector<float> values(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		values[i] = static_cast<float>((i * 37) % 23) - 11.0F;
	}
	return values;
}

// The selection along an axis of a contiguous source of three axes, a line
// at a time with a stable sort.
selection_type select_serially(
	const extent_list_type &extents,
	std::size_t axis,
	std::size_t kept_count,
	const std::vector<float> &source
)
{
	const extent_list_type strides = {
		extents[1] * extents[2],
		extents[2],
		1
	};
	auto kept_extents = extents;
	kept_extents[axis] = kept_count;
	const extent_list_type kept_strides = {
		kept_extents[1] * kept_extents[2],
		kept_extents[2],
		1
	};

	selection_type result;
	result.first.resize(count_elements(kept_extents));
	result.second.resize(count_elements(kept_extents));
	const auto other = (axis + 1) % 3;
	const auto another = (axis + 2) % 3;
	std::vector<std::int64_t> order(extents[axis]);
	for (std::size_t a = 0; a < extents[other]; ++a)
	{
		for (std::size_t b = 0; b < extents[another]; ++b)
		{
			const auto line = a * strides[other] + b * strides[another];
			std::iota(order.begin(), order.end(), std::int64_t(0));
			std::stable_sort(
				order.begin(),
				order.end(),
				[&] (std::int64_t left, std::int64_t right)
				{
					const auto step = strides[axis];
					return portable::exceeds(
						source[line + static_cast<std::size_t>(left) * step],
						source[line + static_cast<std::size_t>(right) * step]
					);
				}
			);

			const auto kept_line =
				a * kept_strides[other] + b * kept_strides[another];
			for (std::size_t i = 0; i < kept_count; ++i)
			{
				const auto position = static_cast<std::size_t>(order[i]);
				const auto place = kept_line + i * kept_strides[axis];
				result.first[place] = source[line + position * strides[axis]];
				result.second[place] = order[i];
			}
		}
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"top_selection_loop_functor should select the elements of every line "
	"that go first, each before the next",
	"[top_selection_loop_functor]"
)
{
	// Two rows of four elements.
	const std::vector<float> source = { 10, 13, 11, 12, 23, 20, 22, 21 };
	const auto minimum_slab_count = GENERATE(std::size_t(2), std::size_t(64));
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	SECTION( "along the rows" )
	{
		const auto selection =
			select_largest({ 2, 4 }, 1, 2, minimum_slab_count, source, pool);

		CHECK( selection.first == std::vector<float>{ 13, 12, 23, 22 } );
		CHECK( selection.second == std::vector<std::int64_t>{ 1, 3, 0, 2 } );
	}

	SECTION( "along the columns" )
	{
		const auto selection =
			select_largest({ 2, 4 }, 0, 1, minimum_slab_count, source, pool);

		CHECK( selection.first == std::vector<float>{ 23, 20, 22, 21 } );
		CHECK( selection.second == std::vector<std::int64_t>{ 1, 1, 1, 1 } );
	}
}

TEST_CASE(
	"top_selection_loop_functor should put the smaller position first "
	"among equal elements, and a not-a-number before every number",
	"[top_selection_loop_functor]"
)
{
	const std::vector<float> source = {
		3, not_a_number, 7, 3, not_a_number, 7, -1
	};

	const auto selection =
		select_largest({ 7 }, 0, 6, 2, source, *get_serial_pool());

	CHECK(
		selection.second == std::vector<std::int64_t>{ 1, 4, 2, 5, 0, 3 }
	);
	CHECK( selection.first[2] == 7.0F );
	CHECK( selection.first[5] == 3.0F );
}

TEST_CASE(
	"top_selection_loop_functor should give the same elements by lines and "
	"by blocks",
	"[top_selection_loop_functor]"
)
{
	// Lines and slabs that are some whole groups of elements and a few more.
	const extent_list_type extents = { 5, 7, 90 };
	const auto source = make_values(5 * 7 * 90);
	const auto axis = GENERATE(std::size_t(0), std::size_t(1), std::size_t(2));
	const auto kept_count = GENERATE_COPY(
		std::size_t(1),
		std::size_t(3),
		extents[axis]
	);
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	const auto by_lines =
		select_largest(extents, axis, kept_count, 100000, source, pool);
	const auto by_blocks =
		select_largest(extents, axis, kept_count, 2, source, pool);

	const auto expected = select_serially(extents, axis, kept_count, source);
	CHECK( by_lines == expected );
	CHECK( by_blocks == expected );
}

TEST_CASE(
	"top_selection_loop_functor should give the same elements when the "
	"threads share the lines of one batch element",
	"[top_selection_loop_functor]"
)
{
	// One batch element of 4096 lines of 64 elements, which is several
	// grains of work for every thread.
	const extent_list_type extents = { 64, 64, 64 };
	const auto source = make_values(64 * 64 * 64);
	thread_pool threads(4);

	const auto selection = select_largest(extents, 0, 5, 2, source, threads);

	CHECK( selection == select_serially(extents, 0, 5, source) );
}

TEST_CASE(
	"top_selection_loop_functor should give the same elements when a slab "
	"holds fewer than two blocks worth a thread",
	"[top_selection_loop_functor]"
)
{
	// One batch element of 16 lines of 16384 elements. The threads would
	// share the lines one each.
	const auto minimum_block_count =
		GENERATE(std::size_t(8), std::size_t(9), std::size_t(64));
	const extent_list_type extents = { 16384, 4, 4 };
	const auto source = make_values(16384 * 16);
	thread_pool threads(4);

	const auto selection = select_largest(
		extents,
		0,
		5,
		2,
		source,
		threads,
		minimum_block_count
	);

	CHECK( selection == select_serially(extents, 0, 5, source) );
}

TEST_CASE(
	"top_selection_loop_functor should give the same elements when the "
	"threads share the chunks of a line",
	"[top_selection_loop_functor]"
)
{
	// Lines of several grains of work, and fewer of them than threads.
	const auto line_size =
		std::max<std::size_t>(6 * get_parallel_grain_size(), 32768);
	const auto line_count = GENERATE(std::size_t(1), std::size_t(2));
	const auto kept_count = GENERATE(
		std::size_t(1),
		std::size_t(64),
		std::size_t(5000)
	);
	const extent_list_type extents = { line_count, 1, line_size };
	std::vector<float> source(line_count * line_size);
	thread_pool threads(4);

	SECTION( "equal elements all along the line" )
	{
		source = make_values(source.size());
	}

	SECTION( "the elements that go first at the end of the line" )
	{
		for (std::size_t i = 0; i < source.size(); ++i)
		{
			source[i] = static_cast<float>((i % line_size) / 700);
		}
	}

	SECTION( "the elements that go first at the start of the line" )
	{
		for (std::size_t i = 0; i < source.size(); ++i)
		{
			source[i] = -static_cast<float>((i % line_size) / 700);
		}
	}

	SECTION( "not-a-numbers in every chunk" )
	{
		source = make_values(source.size());
		for (std::size_t i = 0; i < source.size(); i += 4099)
		{
			source[i] = not_a_number;
		}
	}

	const auto selection =
		select_largest(extents, 2, kept_count, 2, source, threads);

	const auto expected = select_serially(extents, 2, kept_count, source);
	CHECK( selection.second == expected.second );
	CHECK(
		select_largest(extents, 2, kept_count, 2, source, *get_serial_pool())
			.second == expected.second
	);
	for (std::size_t i = 0; i < expected.second.size(); ++i)
	{
		const auto line = i / kept_count * line_size;
		const auto position = static_cast<std::size_t>(expected.second[i]);
		const auto element = source[line + position];
		REQUIRE((
			(std::isnan(element) && std::isnan(selection.first[i])) ||
			selection.first[i] == element
		));
	}
}

TEST_CASE(
	"top_selection_loop_functor should select a slab of more runs than are "
	"kept at a time",
	"[top_selection_loop_functor]"
)
{
	// The source is the first three columns of 6 x 150 x 4 elements, so a
	// slab of the two last axes is 150 runs of three elements.
	const extent_list_type extents = { 6, 150, 3 };
	const std::vector<std::ptrdiff_t> source_strides = { 600, 4, 1 };
	const auto padded = make_values(6 * 150 * 4);
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	const auto selection = select_largest(
		strided_layout::make_custom_layout(
			make_span(extents),
			make_span(source_strides)
		),
		extents,
		0,
		2,
		2,
		padded.data(),
		pool
	);

	std::vector<float> source(6 * 150 * 3);
	for (std::size_t i = 0; i < source.size(); ++i)
	{
		source[i] = padded[4 * (i / 3) + i % 3];
	}
	CHECK( selection == select_serially(extents, 0, 2, source) );
}

TEST_CASE(
	"top_selection_loop_functor should select the few elements to keep "
	"among groups with none",
	"[top_selection_loop_functor]"
)
{
	// Along the axis, a larger element than any before it comes every 211
	// elements. The lines of a slab are two groups and a few more.
	const auto axis = GENERATE(std::size_t(0), std::size_t(2));
	extent_list_type extents = { 70, 1, 70 };
	extents[axis] = 2000;
	auto source = make_values(70 * 2000);
	for (std::size_t i = 0; i < source.size(); ++i)
	{
		const auto position = axis == 0 ? i / 70 : i % 2000;
		const auto line = axis == 0 ? i % 70 : i / 2000;
		if ((position + 3 * line) % 211 == 0)
		{
			source[i] = static_cast<float>(100 + position);
		}
	}
	const auto kept_count = GENERATE(std::size_t(1), std::size_t(3));

	const auto selection = select_largest(
		extents,
		axis,
		kept_count,
		2,
		source,
		*get_serial_pool()
	);

	CHECK( selection == select_serially(extents, axis, kept_count, source) );
}

TEST_CASE(
	"top_selection_loop_functor should select from a source that is not "
	"contiguous",
	"[top_selection_loop_functor]"
)
{
	// The source is every other column of 4 x 80 elements.
	const extent_list_type extents = { 4, 1, 40 };
	const std::vector<std::ptrdiff_t> source_strides = { 80, 80, 2 };
	auto padded = make_values(4 * 80);
	padded[2 * 80 + 2 * 17] = not_a_number;
	const auto axis = GENERATE(std::size_t(0), std::size_t(2));
	const auto kept_count = GENERATE(std::size_t(1), std::size_t(3));
	const auto minimum_slab_count = GENERATE(std::size_t(2), std::size_t(64));

	const auto selection = select_largest(
		strided_layout::make_custom_layout(
			make_span(extents),
			make_span(source_strides)
		),
		extents,
		axis,
		kept_count,
		minimum_slab_count,
		padded.data(),
		*get_serial_pool()
	);

	std::vector<float> source(4 * 40);
	for (std::size_t i = 0; i < source.size(); ++i)
	{
		source[i] = padded[2 * i];
	}
	const auto expected = select_serially(extents, axis, kept_count, source);
	CHECK( selection.second == expected.second );
}

TEST_CASE(
	"top_selection_loop_functor should write nothing when no element is "
	"kept",
	"[top_selection_loop_functor]"
)
{
	const std::vector<float> source = { 1, 2, 3, 4, 5, 6 };
	const auto minimum_slab_count = GENERATE(std::size_t(2), std::size_t(64));
	const auto axis = GENERATE(std::size_t(0), std::size_t(1));

	const auto selection = select_largest(
		{ 2, 3 },
		axis,
		0,
		minimum_slab_count,
		source,
		*get_serial_pool()
	);

	CHECK( selection.first.empty() );
	CHECK( selection.second.empty() );
}
