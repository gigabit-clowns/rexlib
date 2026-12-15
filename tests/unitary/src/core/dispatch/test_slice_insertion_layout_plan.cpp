// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/core/dispatch/slice_insertion_layout_plan.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;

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

const std::array<std::size_t, 5> core_ranks = {{ 3, 3, 2, 2, 1 }};

/**
 * @brief Plan an insertion whose transforms are the fourth input and that
 * has no input belonging to a shift.
 */
slice_insertion_layout_plan plan_without_shifts(
	span<const operand_descriptor> outputs,
	span<const operand_descriptor> inputs
)
{
	return slice_insertion_layout_plan(
		outputs, inputs, make_span(core_ranks), 3, span<const std::size_t>()
	);
}

} // anonymous namespace

TEST_CASE(
	"slice_insertion_layout_plan should peel the cores off and read the "
	"extents from them",
	"[slice_insertion_layout_plan]"
)
{
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 8, 8, 5 }), make_descriptor({ 8, 8, 5 })
	};
	const std::array<operand_descriptor, 5> inputs = {
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 3, 4, 3 }),
		make_descriptor({ 3, 3, 4 }),
		make_descriptor({ 3 })
	};

	const auto plan =
		plan_without_shifts(make_span(outputs), make_span(inputs));

	CHECK( plan.get_volume_extent() == 8 );
	CHECK( plan.get_slice_extent() == 4 );
	CHECK( plan.get_output_core_extents(0).size() == 3 );
	CHECK( plan.get_output_core_strides(0).size() == 3 );
	CHECK( plan.get_output_core_strides(0)[0] == 40 );
	CHECK( plan.get_input_core_extents(2).size() == 2 );
	CHECK( plan.get_input_core_extents(2)[1] == 3 );
	CHECK( plan.get_input_core_strides(3)[0] == 4 );
	CHECK( plan.get_input_core_extents(4).size() == 1 );
	CHECK( plan.get_input_core_extents(4)[0] == 3 );
}

TEST_CASE(
	"slice_insertion_layout_plan should reduce the batch axes the "
	"accumulators lack into them",
	"[slice_insertion_layout_plan]"
)
{
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 8, 8, 5 }), make_descriptor({ 8, 8, 5 })
	};
	const std::array<operand_descriptor, 5> inputs = {
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 3, 4, 3 }),
		make_descriptor({ 3, 3, 4 }),
		make_descriptor({ 3 })
	};

	const auto plan =
		plan_without_shifts(make_span(outputs), make_span(inputs));

	CHECK( plan.get_kept_count() == 1 );
	CHECK( plan.get_slice_count() == 3 );
	CHECK( plan.get_image_count() == 1 );
	CHECK( plan.get_shift_count() == 1 );
	CHECK( plan.get_kept_layout().get_rank() == 0 );
	CHECK( plan.get_kept_layout().get_number_of_operands() == 7 );

	const auto &slices = plan.get_slice_layout();
	CHECK( slices.get_rank() == 1 );
	CHECK( slices.get_number_of_operands() == 5 );
	CHECK( slices.get_strides(0)[0] == 0 );
	CHECK( slices.get_strides(2)[0] == 12 );
	CHECK( slices.get_strides(3)[0] == 12 );
	CHECK( slices.get_strides(4)[0] == 0 );
	CHECK( plan.get_image_layout().get_number_of_operands() == 5 );
	CHECK( plan.get_shift_layout().get_number_of_operands() == 5 );
}

TEST_CASE(
	"slice_insertion_layout_plan should keep the batch axes the accumulators "
	"carry",
	"[slice_insertion_layout_plan]"
)
{
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 2, 1, 8, 8, 5 }), make_descriptor({ 2, 1, 8, 8, 5 })
	};
	const std::array<operand_descriptor, 5> inputs = {
		make_descriptor({ 2, 1, 8, 8, 5 }),
		make_descriptor({ 2, 1, 8, 8, 5 }),
		make_descriptor({ 3, 4, 3 }),
		make_descriptor({ 2, 3, 3, 4 }),
		make_descriptor({ 3 })
	};

	const auto plan =
		plan_without_shifts(make_span(outputs), make_span(inputs));

	CHECK( plan.get_kept_count() == 2 );
	CHECK( plan.get_slice_count() == 3 );

	const auto &kept = plan.get_kept_layout();
	CHECK( kept.get_rank() == 1 );
	CHECK( kept.get_strides(0)[0] == 320 );
	CHECK( kept.get_strides(2)[0] == 0 );
	CHECK( kept.get_strides(3)[0] == 36 );
	CHECK( kept.get_strides(5)[0] == 320 );
	CHECK( kept.get_offset(5) == 0 );

	const auto &slices = plan.get_slice_layout();
	CHECK( slices.get_rank() == 1 );
	CHECK( slices.get_strides(0)[0] == 0 );
	CHECK( slices.get_strides(2)[0] == 12 );
	CHECK( slices.get_strides(3)[0] == 12 );
}

TEST_CASE(
	"slice_insertion_layout_plan should keep the batch axes along which the "
	"accumulators repeat one volume",
	"[slice_insertion_layout_plan]"
)
{
	const std::vector<std::size_t> extents = { 2, 8, 8, 5 };
	const operand_descriptor repeated(
		strided_layout::make_custom_layout(
			make_span(extents),
			make_span(std::vector<std::ptrdiff_t>{ 0, 40, 5, 1 }),
			0
		),
		numerical_type::float32,
		nullptr
	);
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 2, 8, 8, 5 }), make_descriptor({ 2, 8, 8, 5 })
	};
	const std::array<operand_descriptor, 5> inputs = {
		repeated,
		repeated,
		make_descriptor({ 2, 4, 3 }),
		make_descriptor({ 2, 3, 4 }),
		make_descriptor({ 3 })
	};

	const auto plan =
		plan_without_shifts(make_span(outputs), make_span(inputs));

	CHECK( plan.get_kept_count() == 2 );
	CHECK( plan.get_slice_count() == 1 );

	const auto &kept = plan.get_kept_layout();
	REQUIRE( kept.get_rank() == 1 );
	CHECK( kept.get_strides(0)[0] == 0 );
	CHECK( kept.get_strides(2)[0] == 12 );
	CHECK( kept.get_strides(5)[0] == 320 );
	CHECK_FALSE( plan.output_matches_accumulator(0) );
}

TEST_CASE(
	"slice_insertion_layout_plan should tell an output laid out as its "
	"accumulator from one that is not",
	"[slice_insertion_layout_plan]"
)
{
	const std::vector<std::size_t> extents = { 8, 8, 5 };
	const operand_descriptor shifted(
		strided_layout::make_custom_layout(
			make_span(extents),
			make_span(std::vector<std::ptrdiff_t>{ 40, 5, 1 }),
			7
		),
		numerical_type::float32,
		nullptr
	);
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 8, 8, 5 }), shifted
	};
	const std::array<operand_descriptor, 5> inputs = {
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 4, 3 }),
		make_descriptor({ 3, 4 }),
		make_descriptor({ 3 })
	};

	const auto plan =
		plan_without_shifts(make_span(outputs), make_span(inputs));

	CHECK( plan.output_matches_accumulator(0) );
	CHECK_FALSE( plan.output_matches_accumulator(1) );
	CHECK( plan.get_kept_count() == 1 );
	CHECK( plan.get_slice_count() == 1 );
}

TEST_CASE(
	"slice_insertion_layout_plan should reject an operand with fewer axes "
	"than its core",
	"[slice_insertion_layout_plan]"
)
{
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 8, 8, 5 }), make_descriptor({ 8, 8, 5 })
	};
	const std::array<operand_descriptor, 5> inputs = {
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 3 }),
		make_descriptor({ 3, 4 }),
		make_descriptor({ 3 })
	};

	CHECK_THROWS_AS(
		plan_without_shifts(make_span(outputs), make_span(inputs)),
		std::invalid_argument
	);
}

TEST_CASE(
	"slice_insertion_layout_plan should take a reduced axis along which no "
	"transform steps as an axis of images",
	"[slice_insertion_layout_plan]"
)
{
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 8, 8, 5 }), make_descriptor({ 8, 8, 5 })
	};
	const std::array<operand_descriptor, 5> inputs = {
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 4, 1, 4, 3 }),
		make_descriptor({ 3, 3, 4 }),
		make_descriptor({ 3 })
	};

	const auto plan =
		plan_without_shifts(make_span(outputs), make_span(inputs));

	CHECK( plan.get_slice_count() == 3 );
	CHECK( plan.get_image_count() == 4 );
	CHECK( plan.get_shift_count() == 1 );

	const auto &slices = plan.get_slice_layout();
	REQUIRE( slices.get_rank() == 1 );
	CHECK( slices.get_strides(2)[0] == 0 );
	CHECK( slices.get_strides(3)[0] == 12 );

	const auto &images = plan.get_image_layout();
	REQUIRE( images.get_rank() == 1 );
	CHECK( images.get_strides(2)[0] == 12 );
	CHECK( images.get_strides(3)[0] == 0 );
	CHECK( images.get_offset(2) == 0 );
}

TEST_CASE(
	"slice_insertion_layout_plan should take a radial weight that steps "
	"where no transform does as belonging to an image",
	"[slice_insertion_layout_plan]"
)
{
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 8, 8, 5 }), make_descriptor({ 8, 8, 5 })
	};
	const std::array<operand_descriptor, 5> inputs = {
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 4, 3 }),
		make_descriptor({ 3, 1, 3, 4 }),
		make_descriptor({ 6, 3 })
	};

	const auto plan =
		plan_without_shifts(make_span(outputs), make_span(inputs));

	CHECK( plan.get_slice_count() == 3 );
	CHECK( plan.get_image_count() == 6 );
	CHECK( plan.get_shift_count() == 1 );
	CHECK( plan.get_image_layout().get_strides(4)[0] == 3 );
}

TEST_CASE(
	"slice_insertion_layout_plan should leave to the shifts the reduced "
	"axes along which only what belongs to a shift steps",
	"[slice_insertion_layout_plan]"
)
{
	// The inputs: the accumulators, the slices, the transforms, the shifts,
	// a weight per shift and the radial weights.
	const std::array<std::size_t, 7> ranks = {{ 3, 3, 2, 2, 1, 0, 1 }};
	const std::array<std::size_t, 2> shift_inputs = {{ 4, 5 }};
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 8, 8, 5 }), make_descriptor({ 8, 8, 5 })
	};
	const std::array<operand_descriptor, 7> inputs = {
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 4, 1, 1, 4, 3 }),
		make_descriptor({ 3, 1, 3, 4 }),
		make_descriptor({ 5, 2 }),
		make_descriptor({ 4, 3, 5 }),
		make_descriptor({ 3 })
	};

	const slice_insertion_layout_plan plan(
		make_span(outputs),
		make_span(inputs),
		make_span(ranks),
		3,
		make_span(shift_inputs)
	);

	CHECK( plan.get_slice_count() == 3 );
	CHECK( plan.get_image_count() == 4 );
	CHECK( plan.get_shift_count() == 5 );

	const auto &slices = plan.get_slice_layout();
	REQUIRE( slices.get_rank() == 1 );
	CHECK( slices.get_strides(3)[0] == 12 );
	CHECK( slices.get_strides(5)[0] == 5 );

	const auto &images = plan.get_image_layout();
	REQUIRE( images.get_rank() == 1 );
	CHECK( images.get_strides(2)[0] == 12 );
	CHECK( images.get_strides(5)[0] == 15 );

	const auto &shifts = plan.get_shift_layout();
	REQUIRE( shifts.get_rank() == 1 );
	CHECK( shifts.get_number_of_operands() == 7 );
	CHECK( shifts.get_strides(2)[0] == 0 );
	CHECK( shifts.get_strides(3)[0] == 0 );
	CHECK( shifts.get_strides(4)[0] == 2 );
	CHECK( shifts.get_strides(5)[0] == 1 );
}

TEST_CASE(
	"slice_insertion_layout_plan should traverse a group in the order of "
	"the frame, whatever the strides",
	"[slice_insertion_layout_plan]"
)
{
	// Transforms whose first batch axis is the innermost in memory.
	const std::vector<std::size_t> extents = { 2, 3, 3, 4 };
	const operand_descriptor transforms(
		strided_layout::make_custom_layout(
			make_span(extents),
			make_span(std::vector<std::ptrdiff_t>{ 12, 24, 4, 1 }),
			0
		),
		numerical_type::float32,
		nullptr
	);
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 8, 8, 5 }), make_descriptor({ 8, 8, 5 })
	};
	const std::array<operand_descriptor, 5> inputs = {
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 4, 3 }),
		transforms,
		make_descriptor({ 3 })
	};

	const auto plan =
		plan_without_shifts(make_span(outputs), make_span(inputs));

	CHECK( plan.get_slice_count() == 6 );
	const auto &slices = plan.get_slice_layout();
	REQUIRE( slices.get_rank() == 2 );
	CHECK( slices.get_extents()[0] == 3 );
	CHECK( slices.get_extents()[1] == 2 );
	CHECK( slices.get_strides(3)[0] == 24 );
	CHECK( slices.get_strides(3)[1] == 12 );
}

TEST_CASE(
	"slice_insertion_layout_plan should count no slice along an axis of "
	"extent 0",
	"[slice_insertion_layout_plan]"
)
{
	// No transform, or transforms that repeat along an axis without images.
	const auto transform_extent = GENERATE(std::size_t(0), std::size_t(1));
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 8, 8, 5 }), make_descriptor({ 8, 8, 5 })
	};
	const std::array<operand_descriptor, 5> inputs = {
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 0, 4, 3 }),
		make_descriptor({ transform_extent, 3, 4 }),
		make_descriptor({ 3 })
	};

	const auto plan =
		plan_without_shifts(make_span(outputs), make_span(inputs));

	CHECK( plan.get_kept_count() == 1 );
	CHECK( plan.get_slice_count() == 0 );
	CHECK( plan.get_image_count() == 1 );
	CHECK( plan.get_shift_count() == 1 );
}

TEST_CASE(
	"slice_insertion_layout_plan should count no kept element when the "
	"accumulators are empty",
	"[slice_insertion_layout_plan]"
)
{
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 0, 1, 8, 8, 5 }), make_descriptor({ 0, 1, 8, 8, 5 })
	};
	const std::array<operand_descriptor, 5> inputs = {
		make_descriptor({ 0, 1, 8, 8, 5 }),
		make_descriptor({ 0, 1, 8, 8, 5 }),
		make_descriptor({ 3, 4, 3 }),
		make_descriptor({ 3, 3, 4 }),
		make_descriptor({ 3 })
	};

	const auto plan =
		plan_without_shifts(make_span(outputs), make_span(inputs));

	CHECK( plan.get_kept_count() == 0 );
	CHECK( plan.get_slice_count() == 3 );
}
