// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/scan/scan_loop_functor.hpp>

#include <backends/cpu/skeletons/reduction/sum_fold.hpp>
#include <backends/cpu/skeletons/scan/scan_kernel.hpp>
#include <backends/cpu/skeletons/scan/scan_layout_plan.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include "../../hardware/mock/serial_pool.hpp"

#include <cstddef>
#include <tuple>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

using sum_scan_functor = scan_loop_functor<sum_fold, float, float>;

// Add the elements of a contiguous operand along an axis, into a given
// place.
void accumulate(
	const std::vector<std::size_t> &extents,
	std::size_t axis,
	std::size_t minimum_slab_count,
	float *result,
	const float *values,
	thread_pool &pool
)
{
	const operand_descriptor operand(
		strided_layout::make_contiguous_layout(make_span(extents)),
		numerical_type::float32,
		nullptr
	);
	scan_layout_plan plan(operand, operand, axis, minimum_slab_count);

	const sum_scan_functor functor(scan_kernel<sum_fold>(), std::move(plan));
	functor(
		std::make_tuple(result),
		std::make_tuple(values),
		std::make_tuple(),
		pool
	);
}

// Values no two partial sums of which are equal by accident.
std::vector<float> make_values(std::size_t count)
{
	std::vector<float> values(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		values[i] = static_cast<float>((i * 37) % 101) / 7.0F - 5.0F;
	}
	return values;
}

// The sums along an axis of a contiguous operand of three axes, an element
// at a time.
std::vector<float> accumulate_serially(
	const std::vector<std::size_t> &extents,
	std::size_t axis,
	const std::vector<float> &values
)
{
	const std::vector<std::size_t> strides = {
		extents[1] * extents[2],
		extents[2],
		1
	};
	std::vector<float> result(values);
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		const auto position = (i / strides[axis]) % extents[axis];
		if (position > 0)
		{
			result[i] = result[i - strides[axis]] + values[i];
		}
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"scan_loop_functor should scan every line along the axis",
	"[scan_loop_functor]"
)
{
	// Two rows of three elements.
	const std::vector<float> values = { 1, 2, 4, 8, 16, 32 };
	std::vector<float> result(values.size(), -1.0F);
	const auto minimum_slab_count = GENERATE(std::size_t(2), std::size_t(64));
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	SECTION( "along the rows" )
	{
		accumulate(
			{ 2, 3 },
			1,
			minimum_slab_count,
			result.data(),
			values.data(),
			pool
		);

		CHECK( result == std::vector<float>{ 1, 3, 7, 8, 24, 56 } );
	}

	SECTION( "along the columns" )
	{
		accumulate(
			{ 2, 3 },
			0,
			minimum_slab_count,
			result.data(),
			values.data(),
			pool
		);

		CHECK( result == std::vector<float>{ 1, 2, 4, 9, 18, 36 } );
	}
}

TEST_CASE(
	"scan_loop_functor should give the same elements by lines and by slabs",
	"[scan_loop_functor]"
)
{
	const std::vector<std::size_t> extents = { 5, 7, 96 };
	const auto values = make_values(5 * 7 * 96);
	const auto axis = GENERATE(std::size_t(0), std::size_t(1), std::size_t(2));
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	std::vector<float> by_lines(values.size(), -1.0F);
	accumulate(extents, axis, 100000, by_lines.data(), values.data(), pool);
	std::vector<float> by_slabs(values.size(), -1.0F);
	accumulate(extents, axis, 2, by_slabs.data(), values.data(), pool);

	const auto expected = accumulate_serially(extents, axis, values);
	CHECK( by_lines == expected );
	CHECK( by_slabs == expected );
}

TEST_CASE(
	"scan_loop_functor should scan an operand onto itself",
	"[scan_loop_functor]"
)
{
	const std::vector<std::size_t> extents = { 3, 4, 8 };
	const auto values = make_values(3 * 4 * 8);
	const auto axis = GENERATE(std::size_t(0), std::size_t(1), std::size_t(2));
	const auto minimum_slab_count = GENERATE(std::size_t(2), std::size_t(64));

	auto result = values;
	accumulate(
		extents,
		axis,
		minimum_slab_count,
		result.data(),
		result.data(),
		*get_serial_pool()
	);

	CHECK( result == accumulate_serially(extents, axis, values) );
}

TEST_CASE(
	"scan_loop_functor should do nothing along an axis without elements",
	"[scan_loop_functor]"
)
{
	std::vector<float> result = { -1.0F };

	accumulate(
		{ 3, 0 },
		1,
		2,
		result.data(),
		result.data(),
		*get_serial_pool()
	);

	CHECK( result == std::vector<float>{ -1.0F } );
}
