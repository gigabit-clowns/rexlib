// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/scatter/scatter_loop_functor.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/scan_layout_plan.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include "../../hardware/mock/serial_pool.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <random>
#include <tuple>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

using shape_type = std::vector<std::size_t>;
using sum_scatter_functor = scatter_loop_functor<portable::sum_reducer, float>;

strided_layout make_contiguous(const shape_type &shape)
{
	return strided_layout::make_contiguous_layout(make_span(shape));
}

// The operands of a scatter: a layout and the memory of each.
struct scatter_operands
{
	strided_layout result_layout;
	strided_layout value_layout;
	strided_layout position_layout;
	strided_layout addend_layout;
	float *result;
	const float *value;
	const std::int64_t *positions;
	const float *addends;
};

// Add the addends into the result along an axis. The threads take blocks of
// at least two positions of a slab.
void scatter(
	const scatter_operands &operands,
	std::size_t axis,
	std::size_t minimum_slab_count,
	thread_pool &pool
)
{
	const operand_descriptor result(
		operands.result_layout, numerical_type::float32, nullptr
	);
	const std::array<operand_descriptor, 3> inputs = {{
		operand_descriptor(
			operands.value_layout, numerical_type::float32, nullptr
		),
		operand_descriptor(
			operands.addend_layout, numerical_type::float32, nullptr
		),
		operand_descriptor(
			operands.position_layout, numerical_type::int64, nullptr
		)
	}};
	scan_layout_plan plan(
		make_span(&result, 1),
		make_span(inputs),
		axis,
		minimum_slab_count
	);

	const sum_scatter_functor functor(std::move(plan), 2);
	functor(
		std::make_tuple(operands.result),
		std::make_tuple(
			operands.value, operands.positions, operands.addends
		),
		std::make_tuple(),
		pool
	);
}

// Values of very different magnitudes, whose sum depends on their order.
std::vector<float> make_values(std::size_t count, unsigned seed)
{
	const std::array<float, 4> scales = {{ 1.0F, 1.0E6F, 1.0E3F, 0.1F }};
	std::mt19937 engine(seed);
	std::vector<float> values(count);
	for (auto &value : values)
	{
		const auto drawn = static_cast<float>(engine() % 101);
		value = (drawn / 7.0F - 7.0F) * scales[engine() % 4];
	}
	return values;
}

// Positions in [-extent, extent).
std::vector<std::int64_t> make_positions(std::size_t count, std::size_t extent)
{
	const auto n = static_cast<std::int64_t>(extent);
	std::mt19937 engine(17);
	std::vector<std::int64_t> positions(count);
	for (auto &position : positions)
	{
		position = static_cast<std::int64_t>(engine()) % (2 * n) - n;
	}
	return positions;
}

std::size_t count_elements(const shape_type &shape)
{
	return shape[0] * shape[1] * shape[2];
}

// The sums of contiguous operands of three axes, one addend at a time in
// the order of the addends along the axis, or in the opposite one.
std::vector<float> scatter_serially(
	const shape_type &value_shape,
	const std::vector<float> &value,
	const shape_type &addend_shape,
	const std::vector<std::int64_t> &positions,
	const std::vector<float> &addends,
	std::size_t axis,
	bool backwards = false
)
{
	auto result = value;
	for (std::size_t i = 0; i < addends.size(); ++i)
	{
		const auto element = backwards ? addends.size() - 1 - i : i;
		std::array<std::size_t, 3> index = {{
			element / (addend_shape[1] * addend_shape[2]),
			(element / addend_shape[2]) % addend_shape[1],
			element % addend_shape[2]
		}};
		auto position = positions[element];
		if (position < 0)
		{
			position += static_cast<std::int64_t>(value_shape[axis]);
		}
		index[axis] = static_cast<std::size_t>(position);
		const auto target =
			(index[0] * value_shape[1] + index[1]) * value_shape[2] +
			index[2];
		result[target] += addends[element];
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"scatter_loop_functor should add every addend at its position",
	"[scatter_loop_functor]"
)
{
	const auto minimum_slab_count = GENERATE(std::size_t(2), std::size_t(64));
	const std::vector<float> value = { 1, 2, 3, 4, 5, 6 };
	const std::vector<std::int64_t> positions = { 1, 0, 1, 0, 0, 0, 1, 1 };
	const std::vector<float> addends = { 10, 20, 30, 40, 50, 60, 70, 80 };
	std::vector<float> result(value.size(), -1.0F);

	SECTION( "along the last axis" )
	{
		// Two rows of three elements, and two rows of four addends.
		scatter(
			{
				make_contiguous({ 2, 3 }),
				make_contiguous({ 2, 3 }),
				make_contiguous({ 2, 4 }),
				make_contiguous({ 2, 4 }),
				result.data(),
				value.data(),
				positions.data(),
				addends.data()
			},
			1,
			minimum_slab_count,
			*get_serial_pool()
		);

		CHECK( result == std::vector<float>{ 61, 42, 3, 114, 155, 6 } );
	}

	SECTION( "along the first axis" )
	{
		// Three rows of two elements, and four rows of two addends.
		scatter(
			{
				make_contiguous({ 3, 2 }),
				make_contiguous({ 3, 2 }),
				make_contiguous({ 4, 2 }),
				make_contiguous({ 4, 2 }),
				result.data(),
				value.data(),
				positions.data(),
				addends.data()
			},
			0,
			minimum_slab_count,
			*get_serial_pool()
		);

		CHECK( result == std::vector<float>{ 51, 122, 113, 84, 5, 6 } );
	}
}

TEST_CASE(
	"scatter_loop_functor should give the same bits by lines and by slabs, "
	"whatever the threads",
	"[scatter_loop_functor]"
)
{
	const auto axis = GENERATE(std::size_t(0), std::size_t(1), std::size_t(2));
	// Above and below the extent of the value along the axis.
	const auto addend_extent = GENERATE(std::size_t(8), std::size_t(200));
	const auto thread_count = GENERATE(
		std::size_t(1), std::size_t(2), std::size_t(3), std::size_t(8)
	);
	const shape_type value_shape = { 9, 10, 96 };
	auto addend_shape = value_shape;
	addend_shape[axis] = addend_extent;
	const auto count = count_elements(addend_shape);
	const auto value = make_values(count_elements(value_shape), 5);
	const auto addends = make_values(count, 11);
	const auto positions = make_positions(count, value_shape[axis]);
	const auto expected = scatter_serially(
		value_shape, value, addend_shape, positions, addends, axis
	);
	const auto backwards = scatter_serially(
		value_shape, value, addend_shape, positions, addends, axis, true
	);
	REQUIRE( expected != backwards );

	thread_pool pool(thread_count);
	const auto minimum_slab_count =
		GENERATE(std::size_t(2), std::size_t(100000));
	std::vector<float> result(value.size(), -1.0F);
	scatter(
		{
			make_contiguous(value_shape),
			make_contiguous(value_shape),
			make_contiguous(addend_shape),
			make_contiguous(addend_shape),
			result.data(),
			value.data(),
			positions.data(),
			addends.data()
		},
		axis,
		minimum_slab_count,
		pool
	);

	CHECK( result == expected );
}

TEST_CASE(
	"scatter_loop_functor should give the same bits when the threads share "
	"the slabs of one batch element",
	"[scatter_loop_functor]"
)
{
	// One batch element of 4096 lines, which is several grains of work for
	// every thread.
	const shape_type value_shape = { 5, 64, 64 };
	const shape_type addend_shape = { 60, 64, 64 };
	const auto count = count_elements(addend_shape);
	const auto value = make_values(count_elements(value_shape), 1);
	const auto addends = make_values(count, 2);
	const auto positions = make_positions(count, 5);
	thread_pool pool(4);

	std::vector<float> result(value.size(), -1.0F);
	scatter(
		{
			make_contiguous(value_shape),
			make_contiguous(value_shape),
			make_contiguous(addend_shape),
			make_contiguous(addend_shape),
			result.data(),
			value.data(),
			positions.data(),
			addends.data()
		},
		0,
		2,
		pool
	);

	CHECK(
		result == scatter_serially(
			value_shape, value, addend_shape, positions, addends, 0
		)
	);
}

TEST_CASE(
	"scatter_loop_functor should serve every line with one line of positions",
	"[scatter_loop_functor]"
)
{
	const auto minimum_slab_count =
		GENERATE(std::size_t(2), std::size_t(100000));
	const shape_type value_shape = { 4, 6, 7 };
	const shape_type addend_shape = { 9, 6, 7 };
	const auto count = count_elements(addend_shape);
	const auto value = make_values(count_elements(value_shape), 3);
	const auto addends = make_values(count, 4);
	const auto positions = make_positions(9, 4);
	std::vector<std::int64_t> repeated(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		repeated[i] = positions[i / 42];
	}

	std::vector<float> result(value.size(), -1.0F);
	scatter(
		{
			make_contiguous(value_shape),
			make_contiguous(value_shape),
			make_contiguous({ 9, 1, 1 }),
			make_contiguous(addend_shape),
			result.data(),
			value.data(),
			positions.data(),
			addends.data()
		},
		0,
		minimum_slab_count,
		*get_serial_pool()
	);

	CHECK(
		result == scatter_serially(
			value_shape, value, addend_shape, repeated, addends, 0
		)
	);
}

TEST_CASE(
	"scatter_loop_functor should walk a slab of more runs than it keeps at a "
	"time",
	"[scatter_loop_functor]"
)
{
	// The addends are the first three columns of 6 x 150 x 4 elements, so a
	// slab of the two last axes is 150 runs of three elements.
	const shape_type value_shape = { 5, 150, 3 };
	const shape_type addend_shape = { 6, 150, 3 };
	const std::vector<std::ptrdiff_t> addend_strides = { 600, 4, 1 };
	const auto value = make_values(count_elements(value_shape), 8);
	const auto padded = make_values(6 * 150 * 4, 9);
	const auto positions = make_positions(6 * 150 * 3, 5);
	thread_pool pool(GENERATE(std::size_t(1), std::size_t(3)));

	std::vector<float> result(value.size(), -1.0F);
	scatter(
		{
			make_contiguous(value_shape),
			make_contiguous(value_shape),
			make_contiguous(addend_shape),
			strided_layout::make_custom_layout(
				make_span(addend_shape),
				make_span(addend_strides)
			),
			result.data(),
			value.data(),
			positions.data(),
			padded.data()
		},
		0,
		2,
		pool
	);

	std::vector<float> addends(6 * 150 * 3);
	for (std::size_t i = 0; i < addends.size(); ++i)
	{
		addends[i] = padded[4 * (i / 3) + i % 3];
	}
	CHECK(
		result == scatter_serially(
			value_shape, value, addend_shape, positions, addends, 0
		)
	);
}

TEST_CASE(
	"scatter_loop_functor should add into the value itself",
	"[scatter_loop_functor]"
)
{
	const auto axis = GENERATE(std::size_t(0), std::size_t(1), std::size_t(2));
	const auto minimum_slab_count = GENERATE(std::size_t(2), std::size_t(64));
	const shape_type value_shape = { 3, 4, 8 };
	auto addend_shape = value_shape;
	addend_shape[axis] = 5;
	const auto count = count_elements(addend_shape);
	const auto value = make_values(count_elements(value_shape), 6);
	const auto addends = make_values(count, 7);
	const auto positions = make_positions(count, value_shape[axis]);

	auto result = value;
	scatter(
		{
			make_contiguous(value_shape),
			make_contiguous(value_shape),
			make_contiguous(addend_shape),
			make_contiguous(addend_shape),
			result.data(),
			result.data(),
			positions.data(),
			addends.data()
		},
		axis,
		minimum_slab_count,
		*get_serial_pool()
	);

	CHECK(
		result == scatter_serially(
			value_shape, value, addend_shape, positions, addends, axis
		)
	);
}

TEST_CASE(
	"scatter_loop_functor should copy one line of the value into every line "
	"of the result",
	"[scatter_loop_functor]"
)
{
	const auto minimum_slab_count = GENERATE(std::size_t(2), std::size_t(64));
	const std::vector<float> value = { 1, 2 };
	const std::vector<std::int64_t> positions = { 0, 0, 0, 1, 1, 1 };
	const std::vector<float> addends = { 10, 20, 30, 40, 50, 60 };

	SECTION( "lines of contiguous elements" )
	{
		std::vector<float> result(6, -1.0F);
		scatter(
			{
				make_contiguous({ 3, 2 }),
				make_contiguous({ 2 }),
				make_contiguous({ 3, 2 }),
				make_contiguous({ 3, 2 }),
				result.data(),
				value.data(),
				positions.data(),
				addends.data()
			},
			1,
			minimum_slab_count,
			*get_serial_pool()
		);

		CHECK( result == std::vector<float>{ 31, 2, 31, 42, 1, 112 } );
	}

	SECTION( "lines across the elements" )
	{
		std::vector<float> result(6, -1.0F);
		scatter(
			{
				make_contiguous({ 2, 3 }),
				make_contiguous({ 2, 1 }),
				make_contiguous({ 2, 3 }),
				make_contiguous({ 2, 3 }),
				result.data(),
				value.data(),
				positions.data(),
				addends.data()
			},
			0,
			minimum_slab_count,
			*get_serial_pool()
		);

		CHECK( result == std::vector<float>{ 11, 21, 31, 42, 52, 62 } );
	}
}

TEST_CASE(
	"scatter_loop_functor should give the value when there is no addend",
	"[scatter_loop_functor]"
)
{
	const auto axis = GENERATE(std::size_t(0), std::size_t(1));
	const auto minimum_slab_count = GENERATE(std::size_t(2), std::size_t(64));
	const std::vector<float> value = { 1, 2, 3, 4, 5, 6 };
	std::vector<float> result(value.size(), -1.0F);
	shape_type addend_shape = { 2, 3 };
	addend_shape[axis] = 0;

	scatter(
		{
			make_contiguous({ 2, 3 }),
			make_contiguous({ 2, 3 }),
			make_contiguous(addend_shape),
			make_contiguous(addend_shape),
			result.data(),
			value.data(),
			nullptr,
			nullptr
		},
		axis,
		minimum_slab_count,
		*get_serial_pool()
	);

	CHECK( result == value );
}
