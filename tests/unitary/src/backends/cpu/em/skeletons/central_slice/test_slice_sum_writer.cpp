// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_sum_writer.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_matching_layout_plan.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

operand_descriptor make_descriptor(std::vector<std::size_t> extents)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		numerical_type::float32,
		nullptr
	);
}

operand_descriptor make_descriptor(
	std::vector<std::size_t> extents,
	std::vector<std::ptrdiff_t> strides,
	std::ptrdiff_t offset
)
{
	return operand_descriptor(
		strided_layout::make_custom_layout(
			make_span(extents),
			make_span(strides),
			offset
		),
		numerical_type::float32,
		nullptr
	);
}

/**
 * @brief Plan the scores of 2 images and 3 shifts, written to an output.
 */
slice_matching_layout_plan make_score_plan(const operand_descriptor &output)
{
	const std::array<operand_descriptor, 7> inputs = {{
		make_descriptor({ 2, 3 }),
		make_descriptor({ 2, 1, 4, 3 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 3, 4 }),
		make_descriptor({ 3, 2 }),
		make_descriptor({ 4 }),
		make_descriptor({ 3 })
	}};
	const std::array<operand_descriptor, 1> outputs = {{ output }};
	const std::array<std::size_t, 7> ranks = {{ 0, 2, 3, 2, 1, 1, 1 }};
	const std::array<std::size_t, 1> shift_inputs = {{ 4 }};
	return slice_matching_layout_plan(
		make_span(outputs),
		make_span(inputs),
		make_span(ranks),
		1,
		2,
		3,
		make_span(shift_inputs)
	);
}

/**
 * @brief Plan two accumulators of 3 samples for each of 2 images, written
 * to two outputs.
 */
slice_matching_layout_plan make_shell_plan(
	const operand_descriptor &first_output,
	const operand_descriptor &second_output
)
{
	const std::array<operand_descriptor, 9> inputs = {{
		make_descriptor({ 2, 3 }),
		make_descriptor({ 2, 3 }),
		make_descriptor({ 2, 4, 3 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 3, 4 }),
		make_descriptor({ 2 }),
		make_descriptor({ 4 }),
		make_descriptor({ 2 }),
		make_descriptor({ 3 })
	}};
	const std::array<operand_descriptor, 2> outputs = {{
		first_output, second_output
	}};
	const std::array<std::size_t, 9> ranks = {{ 1, 1, 2, 3, 2, 1, 1, 0, 1 }};
	const std::array<std::size_t, 2> shift_inputs = {{ 5, 7 }};
	return slice_matching_layout_plan(
		make_span(outputs),
		make_span(inputs),
		make_span(ranks),
		2,
		3,
		4,
		make_span(shift_inputs)
	);
}

/**
 * @brief The offset of an operand of the group layouts at the only kept
 * slice of a plan.
 */
std::ptrdiff_t kept_offset_of(
	const slice_matching_layout_plan &plan,
	std::size_t operand
)
{
	joint_cursor cursor;
	plan.get_kept_slice_layout().seek(cursor, 0);
	return cursor.get_offsets()[operand];
}

} // anonymous namespace

TEST_CASE(
	"slice_sum_writer should write every element of an output without "
	"core axes as its accumulator plus its sum",
	"[slice_sum_writer]"
)
{
	const std::vector<float> accumulators = { 1, 2, 3, 4, 5, 6 };
	const std::vector<double> sums = { 0.5, -2, 10, 0, 100, 0.25 };

	SECTION( "an output laid out as its accumulator" )
	{
		const auto plan = make_score_plan(make_descriptor({ 2, 3 }));
		std::vector<float> results(6, -7.0f);
		const std::array<float*, 1> outputs = {{ results.data() }};
		const std::array<const float*, 1> inputs = {{ accumulators.data() }};
		slice_sum_writer<float> writer(plan);

		writer.write(make_span(outputs), make_span(inputs), sums.data());

		const std::vector<float> expected = { 1.5f, 0, 13, 4, 105, 6.25f };
		CHECK( results == expected );
	}

	SECTION( "an output with strides of its own" )
	{
		// The images backwards, and every other element along the shifts.
		const auto plan = make_score_plan(
			make_descriptor({ 2, 3 }, { -6, 2 }, 6)
		);
		std::vector<float> results(12, -7.0f);
		const std::array<float*, 1> outputs = {{
			results.data() + kept_offset_of(plan, plan.get_output_operand(0))
		}};
		const std::array<const float*, 1> inputs = {{ accumulators.data() }};
		slice_sum_writer<float> writer(plan);

		writer.write(make_span(outputs), make_span(inputs), sums.data());

		const std::vector<float> expected = {
			4, -7, 105, -7, 6.25f, -7,
			1.5f, -7, 0, -7, 13, -7
		};
		CHECK( results == expected );
	}
}

TEST_CASE(
	"slice_sum_writer should add in double precision",
	"[slice_sum_writer]"
)
{
	const auto plan = make_score_plan(make_descriptor({ 2, 3 }));
	const std::vector<float> accumulators(6, 1024.0f);
	// Just over half the spacing of the floats at the accumulator, which
	// is 2^-13. As a float it is that half, a tie that rounds down.
	const auto half_spacing = std::ldexp(1.0, -14);
	const std::vector<double> sums(6, half_spacing + std::ldexp(1.0, -40));
	std::vector<float> results(6);
	const std::array<float*, 1> outputs = {{ results.data() }};
	const std::array<const float*, 1> inputs = {{ accumulators.data() }};
	slice_sum_writer<float> writer(plan);

	writer.write(make_span(outputs), make_span(inputs), sums.data());

	const auto next = std::nextafter(1024.0f, 2048.0f);
	CHECK( results == std::vector<float>(6, next) );
}

TEST_CASE(
	"slice_sum_writer should write the samples of every output, element "
	"by element and output by output",
	"[slice_sum_writer]"
)
{
	// The second output holds its images backwards and every other sample
	// of a core.
	const auto plan = make_shell_plan(
		make_descriptor({ 2, 3 }),
		make_descriptor({ 2, 3 }, { -6, 2 }, 6)
	);
	const std::vector<float> first = { 1, 2, 3, 4, 5, 6 };
	const std::vector<float> second = { 10, 20, 30, 40, 50, 60 };
	const std::vector<double> sums = {
		0.5, 0.25, 0.125, 100, 200, 300,
		-1, -2, -3, 1000, 2000, 3000
	};
	std::vector<float> first_results(6, -7.0f);
	std::vector<float> second_results(12, -7.0f);
	const std::array<float*, 2> outputs = {{
		first_results.data(),
		second_results.data() +
			kept_offset_of(plan, plan.get_output_operand(1))
	}};
	const std::array<const float*, 2> inputs = {{
		first.data(), second.data()
	}};
	slice_sum_writer<float> writer(plan);

	writer.write(make_span(outputs), make_span(inputs), sums.data());

	const std::vector<float> expected_first = {
		1.5f, 2.25f, 3.125f, 3, 3, 3
	};
	const std::vector<float> expected_second = {
		1040, -7, 2050, -7, 3060, -7,
		110, -7, 220, -7, 330, -7
	};
	CHECK( first_results == expected_first );
	CHECK( second_results == expected_second );
}

TEST_CASE(
	"slice_sum_writer should write an output that is its accumulator",
	"[slice_sum_writer]"
)
{
	const auto plan = make_shell_plan(
		make_descriptor({ 2, 3 }), make_descriptor({ 2, 3 })
	);
	std::vector<float> first = { 1, 2, 3, 4, 5, 6 };
	std::vector<float> second = { 10, 20, 30, 40, 50, 60 };
	const std::vector<double> sums = {
		1, 1, 1, 2, 2, 2,
		3, 3, 3, 4, 4, 4
	};
	const std::array<float*, 2> outputs = {{ first.data(), second.data() }};
	const std::array<const float*, 2> inputs = {{
		first.data(), second.data()
	}};
	slice_sum_writer<float> writer(plan);

	writer.write(make_span(outputs), make_span(inputs), sums.data());

	CHECK( first == std::vector<float>({ 2, 3, 4, 7, 8, 9 }) );
	CHECK( second == std::vector<float>({ 12, 22, 32, 44, 54, 64 }) );
}
