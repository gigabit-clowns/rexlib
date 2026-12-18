// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/dispatch/slice_matching_layout_plan.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/broadcast_error.hpp>
#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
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

using descriptor_list = std::vector<operand_descriptor>;

const std::array<std::size_t, 7> core_ranks = {{ 0, 2, 3, 2, 1, 1, 1 }};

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
 * @brief Plan the scores to add to, the images, the volumes, the
 * transforms, the shifts, the CTF parameters and the radial weights.
 */
slice_matching_layout_plan make_plan(const descriptor_list &inputs)
{
	const std::array<operand_descriptor, 1> outputs = {{ inputs[0] }};
	const std::array<std::size_t, 1> shift_inputs = {{ 4 }};
	return slice_matching_layout_plan(
		make_span(outputs),
		make_span(inputs),
		make_span(core_ranks),
		1,
		2,
		3,
		make_span(shift_inputs)
	);
}

/**
 * @brief Scores of 5 images, 3 transforms and 2 shifts: the transforms and
 * the shifts are the same for every image.
 */
descriptor_list make_search_inputs()
{
	return {
		make_descriptor({ 5, 3, 2 }),
		make_descriptor({ 5, 1, 1, 4, 3 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 3, 1, 3, 4 }),
		make_descriptor({ 2, 2 }),
		make_descriptor({ 5, 1, 1, 4 }),
		make_descriptor({ 3 })
	};
}

/**
 * @brief Scores of 5 particles, 3 transforms and 2 shifts, summed over the
 * 4 tilt images of a particle. Every tilt image has its transforms and its
 * CTF.
 */
descriptor_list make_tilt_inputs()
{
	return {
		make_descriptor({ 5, 1, 3, 2 }),
		make_descriptor({ 5, 4, 1, 1, 4, 3 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 5, 4, 3, 1, 3, 4 }),
		make_descriptor({ 2, 2 }),
		make_descriptor({ 5, 4, 1, 1, 4 }),
		make_descriptor({ 3 })
	};
}

/**
 * @brief The offset of an operand at a position of the traversal of a
 * layout.
 */
std::ptrdiff_t offset_at(
	const joint_layout &layout,
	std::size_t position,
	std::size_t operand
)
{
	joint_cursor cursor;
	layout.seek(cursor, position);
	return cursor.get_offsets()[operand];
}

} // anonymous namespace

TEST_CASE(
	"slice_matching_layout_plan should peel the cores off and read the "
	"extents from them",
	"[slice_matching_layout_plan]"
)
{
	const auto plan = make_plan(make_search_inputs());

	CHECK( plan.get_volume_extent() == 8 );
	CHECK( plan.get_slice_extent() == 4 );
	CHECK( plan.get_input_count() == 7 );
	CHECK( plan.get_input_core_extents(0).empty() );
	CHECK( plan.get_input_core_extents(1).size() == 2 );
	CHECK( plan.get_input_core_strides(1)[0] == 3 );
	CHECK( plan.get_input_core_strides(2)[0] == 40 );
	CHECK( plan.get_input_core_extents(3)[1] == 4 );
	CHECK( plan.get_input_core_extents(4)[0] == 2 );
	CHECK( plan.get_input_core_extents(5)[0] == 4 );
	CHECK( plan.get_input_core_extents(6)[0] == 3 );
}

TEST_CASE(
	"slice_matching_layout_plan should place the output, the element index "
	"and the index of each input after the inputs",
	"[slice_matching_layout_plan]"
)
{
	const auto plan = make_plan(make_search_inputs());

	CHECK( plan.get_output_count() == 1 );
	CHECK( plan.get_output_operand(0) == 7 );
	CHECK( plan.get_element_operand() == 8 );
	CHECK( plan.get_index_operand(0) == 9 );
	CHECK( plan.get_index_operand(6) == 15 );
	CHECK( plan.get_kept_slice_layout().get_number_of_operands() == 16 );
	CHECK( plan.get_reduced_slice_layout().get_number_of_operands() == 16 );
	CHECK( plan.get_image_layout().get_number_of_operands() == 16 );
	CHECK( plan.get_shift_layout().get_number_of_operands() == 16 );
	CHECK( plan.get_element_layout().get_number_of_operands() == 2 );
	CHECK( plan.get_input_layout(5).get_number_of_operands() == 1 );
}

TEST_CASE(
	"slice_matching_layout_plan should split the axes of a search into "
	"slices, images and shifts",
	"[slice_matching_layout_plan]"
)
{
	const auto plan = make_plan(make_search_inputs());

	const auto &kept = plan.get_kept_slice_layout();
	REQUIRE( kept.get_rank() == 1 );
	CHECK( kept.get_extents()[0] == 3 );
	CHECK( kept.get_strides(0)[0] == 2 );
	CHECK( kept.get_strides(1)[0] == 0 );
	CHECK( kept.get_strides(3)[0] == 12 );
	CHECK( kept.get_strides(7)[0] == 2 );

	CHECK( plan.get_reduced_slice_layout().get_rank() == 0 );
	CHECK( plan.get_reduced_slice_layout().compute_element_count() == 1 );

	const auto &images = plan.get_image_layout();
	REQUIRE( images.get_rank() == 1 );
	CHECK( images.get_extents()[0] == 5 );
	CHECK( images.get_strides(0)[0] == 6 );
	CHECK( images.get_strides(1)[0] == 12 );
	CHECK( images.get_strides(3)[0] == 0 );
	CHECK( images.get_strides(5)[0] == 4 );
	CHECK( images.get_strides(6)[0] == 0 );

	const auto &shifts = plan.get_shift_layout();
	REQUIRE( shifts.get_rank() == 1 );
	CHECK( shifts.get_extents()[0] == 2 );
	CHECK( shifts.get_strides(0)[0] == 1 );
	CHECK( shifts.get_strides(1)[0] == 0 );
	CHECK( shifts.get_strides(4)[0] == 2 );
}

TEST_CASE(
	"slice_matching_layout_plan should place the operands in the layout of "
	"the kept slices alone",
	"[slice_matching_layout_plan]"
)
{
	auto inputs = make_search_inputs();
	inputs[1] = make_descriptor({ 5, 1, 1, 4, 3 }, { 24, 0, 0, 6, 2 }, 7);
	inputs[4] = make_descriptor({ 2, 2 }, { -2, 1 }, 2);

	const auto plan = make_plan(inputs);

	CHECK( plan.get_kept_slice_layout().get_offset(1) == 7 );
	CHECK( plan.get_kept_slice_layout().get_offset(4) == 2 );
	CHECK( plan.get_image_layout().get_offset(1) == 0 );
	CHECK( plan.get_image_layout().get_strides(1)[0] == 24 );
	CHECK( plan.get_shift_layout().get_offset(4) == 0 );
	CHECK( plan.get_shift_layout().get_strides(4)[0] == -2 );
	CHECK( plan.get_input_core_strides(1)[0] == 6 );
	CHECK( plan.get_input_core_strides(1)[1] == 2 );
}

TEST_CASE(
	"slice_matching_layout_plan should number the elements of a kept slice "
	"as their layout traverses them",
	"[slice_matching_layout_plan]"
)
{
	const auto plan = make_plan(make_search_inputs());
	const auto &images = plan.get_image_layout();
	const auto &shifts = plan.get_shift_layout();
	const auto &elements = plan.get_element_layout();
	const auto element_operand = plan.get_element_operand();

	REQUIRE( elements.compute_element_count() == 10 );
	for (std::size_t image = 0; image < 5; ++image)
	{
		for (std::size_t shift = 0; shift < 2; ++shift)
		{
			const auto element =
				offset_at(images, image, element_operand) +
				offset_at(shifts, shift, element_operand);
			const auto score =
				offset_at(images, image, 0) + offset_at(shifts, shift, 0);

			CHECK( element == static_cast<std::ptrdiff_t>(2 * image + shift) );
			CHECK(
				offset_at(elements, static_cast<std::size_t>(element), 0) ==
				score
			);
			CHECK(
				offset_at(elements, static_cast<std::size_t>(element), 1) ==
				score
			);
		}
	}
	CHECK( offset_at(plan.get_kept_slice_layout(), 2, element_operand) == 0 );
}

TEST_CASE(
	"slice_matching_layout_plan should number the elements of an input as "
	"its layout traverses them",
	"[slice_matching_layout_plan]"
)
{
	const auto plan = make_plan(make_tilt_inputs());
	const auto &kept = plan.get_kept_slice_layout();
	const auto &reduced = plan.get_reduced_slice_layout();
	const auto &parameters = plan.get_input_layout(5);
	const auto index_operand = plan.get_index_operand(5);

	REQUIRE( kept.compute_element_count() == 15 );
	REQUIRE( reduced.compute_element_count() == 4 );
	REQUIRE( parameters.compute_element_count() == 20 );
	for (std::size_t slice = 0; slice < 15; ++slice)
	{
		for (std::size_t tilt = 0; tilt < 4; ++tilt)
		{
			const auto index =
				offset_at(kept, slice, index_operand) +
				offset_at(reduced, tilt, index_operand);

			CHECK(
				index == static_cast<std::ptrdiff_t>(4 * (slice / 3) + tilt)
			);
			CHECK(
				offset_at(parameters, static_cast<std::size_t>(index), 0) ==
				offset_at(kept, slice, 5) + offset_at(reduced, tilt, 5)
			);
		}
	}
	CHECK( offset_at(plan.get_shift_layout(), 1, index_operand) == 0 );
	CHECK( plan.get_input_layout(6).compute_element_count() == 1 );
	CHECK( plan.get_input_layout(4).compute_element_count() == 2 );
}

TEST_CASE(
	"slice_matching_layout_plan should reduce the slice axes the scores "
	"hold with an extent of one",
	"[slice_matching_layout_plan]"
)
{
	const auto plan = make_plan(make_tilt_inputs());

	const auto &kept = plan.get_kept_slice_layout();
	REQUIRE( kept.get_rank() == 2 );
	CHECK( kept.get_extents()[0] == 3 );
	CHECK( kept.get_extents()[1] == 5 );

	const auto &reduced = plan.get_reduced_slice_layout();
	REQUIRE( reduced.get_rank() == 1 );
	CHECK( reduced.get_extents()[0] == 4 );
	CHECK( reduced.get_strides(0)[0] == 0 );
	CHECK( reduced.get_strides(1)[0] == 12 );
	CHECK( reduced.get_strides(3)[0] == 36 );
	CHECK( reduced.get_strides(5)[0] == 4 );

	CHECK( plan.get_image_layout().get_rank() == 0 );
	CHECK( plan.get_shift_layout().get_rank() == 1 );
	CHECK( plan.get_element_layout().compute_element_count() == 2 );
}

TEST_CASE(
	"slice_matching_layout_plan should reduce every axis into scores "
	"without axes",
	"[slice_matching_layout_plan]"
)
{
	auto inputs = make_search_inputs();
	inputs[0] = make_descriptor({});

	const auto plan = make_plan(inputs);

	CHECK( plan.get_kept_slice_layout().get_rank() == 0 );
	CHECK( plan.get_kept_slice_layout().compute_element_count() == 1 );
	CHECK( plan.get_reduced_slice_layout().compute_element_count() == 3 );
	CHECK( plan.get_image_layout().compute_element_count() == 5 );
	CHECK( plan.get_shift_layout().compute_element_count() == 2 );
	CHECK( plan.get_element_layout().compute_element_count() == 1 );
	CHECK(
		plan.get_image_layout().get_strides(plan.get_element_operand())[0] ==
		0
	);
	CHECK(
		plan.get_shift_layout().get_strides(plan.get_element_operand())[0] ==
		0
	);
}

TEST_CASE(
	"slice_matching_layout_plan should keep the axes along which the scores "
	"repeat one element",
	"[slice_matching_layout_plan]"
)
{
	auto inputs = make_search_inputs();
	inputs[0] = make_descriptor({ 5, 3, 2 }, { 2, 0, 1 }, 0);

	const auto plan = make_plan(inputs);

	const auto &kept = plan.get_kept_slice_layout();
	REQUIRE( kept.get_rank() == 1 );
	CHECK( kept.get_extents()[0] == 3 );
	CHECK( kept.get_strides(0)[0] == 0 );
	CHECK( plan.get_reduced_slice_layout().get_rank() == 0 );
	CHECK( plan.get_element_layout().compute_element_count() == 10 );
}

TEST_CASE(
	"slice_matching_layout_plan should group an axis by the operands that "
	"step along it",
	"[slice_matching_layout_plan]"
)
{
	auto inputs = make_search_inputs();
	// The same transform at every position of its axis.
	inputs[3] = make_descriptor({ 3, 1, 3, 4 }, { 0, 0, 4, 1 }, 0);
	// Shifts that differ from image to image.
	inputs[4] = make_descriptor({ 5, 1, 2, 2 });

	const auto plan = make_plan(inputs);

	CHECK( plan.get_kept_slice_layout().get_rank() == 0 );
	CHECK( plan.get_reduced_slice_layout().get_rank() == 0 );

	const auto &images = plan.get_image_layout();
	REQUIRE( images.get_rank() == 1 );
	CHECK( images.get_extents()[0] == 5 );
	CHECK( images.get_strides(4)[0] == 4 );

	const auto &shifts = plan.get_shift_layout();
	REQUIRE( shifts.get_rank() == 2 );
	CHECK( shifts.get_extents()[0] == 2 );
	CHECK( shifts.get_extents()[1] == 3 );
	CHECK( shifts.get_strides(4)[0] == 2 );
	CHECK( shifts.get_strides(4)[1] == 0 );
	CHECK( plan.get_element_layout().compute_element_count() == 30 );
}

TEST_CASE(
	"slice_matching_layout_plan should find the images, the volumes, the "
	"transforms and the inputs of a shift where it is told",
	"[slice_matching_layout_plan]"
)
{
	// The scores of 5 images, 3 transforms and 2 shifts, then a weight per
	// shift, the shifts, the transforms, the volumes and the images.
	const descriptor_list inputs = {
		make_descriptor({ 5, 3, 2 }),
		make_descriptor({ 2 }),
		make_descriptor({ 2, 2 }),
		make_descriptor({ 3, 1, 3, 4 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 5, 1, 1, 4, 3 })
	};
	const std::array<operand_descriptor, 1> outputs = {{ inputs[0] }};
	const std::array<std::size_t, 6> ranks = {{ 0, 0, 1, 2, 3, 2 }};
	const std::array<std::size_t, 2> shift_inputs = {{ 2, 1 }};

	const slice_matching_layout_plan plan(
		make_span(outputs),
		make_span(inputs),
		make_span(ranks),
		5,
		4,
		3,
		make_span(shift_inputs)
	);

	CHECK( plan.get_volume_extent() == 8 );
	CHECK( plan.get_slice_extent() == 4 );

	const auto &kept = plan.get_kept_slice_layout();
	REQUIRE( kept.get_rank() == 1 );
	CHECK( kept.get_extents()[0] == 3 );
	CHECK( kept.get_strides(3)[0] == 12 );

	const auto &images = plan.get_image_layout();
	REQUIRE( images.get_rank() == 1 );
	CHECK( images.get_extents()[0] == 5 );
	CHECK( images.get_strides(5)[0] == 12 );

	const auto &shifts = plan.get_shift_layout();
	REQUIRE( shifts.get_rank() == 1 );
	CHECK( shifts.get_extents()[0] == 2 );
	CHECK( shifts.get_strides(1)[0] == 1 );
	CHECK( shifts.get_strides(2)[0] == 2 );
}

TEST_CASE(
	"slice_matching_layout_plan should take an input that neither belongs "
	"to a shift nor is told apart as one of an image",
	"[slice_matching_layout_plan]"
)
{
	auto inputs = make_search_inputs();
	// Radial weights that differ from shift to shift.
	inputs[6] = make_descriptor({ 2, 3 });

	const auto plan = make_plan(inputs);

	const auto &images = plan.get_image_layout();
	REQUIRE( images.get_rank() == 2 );
	CHECK( images.get_extents()[0] == 2 );
	CHECK( images.get_extents()[1] == 5 );
	CHECK( plan.get_shift_layout().get_rank() == 0 );
}

TEST_CASE(
	"slice_matching_layout_plan should take the first inputs, as many as "
	"the outputs, as accumulators with a core",
	"[slice_matching_layout_plan]"
)
{
	// Two accumulators of 3 samples for each of 5 images, summed over 3
	// transforms and 2 weighted shifts.
	const descriptor_list inputs = {
		make_descriptor({ 5, 1, 1, 3 }),
		make_descriptor({ 5, 1, 1, 3 }),
		make_descriptor({ 5, 1, 1, 4, 3 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 3, 1, 3, 4 }),
		make_descriptor({ 2, 2 }),
		make_descriptor({ 5, 1, 1, 4 }),
		make_descriptor({ 5, 3, 2 }),
		make_descriptor({ 3 })
	};
	const std::array<operand_descriptor, 2> outputs = {{
		inputs[0],
		make_descriptor({ 5, 1, 1, 3 }, { 6, 0, 0, 2 }, 0)
	}};
	const std::array<std::size_t, 9> ranks = {{ 1, 1, 2, 3, 2, 1, 1, 0, 1 }};
	const std::array<std::size_t, 2> shift_inputs = {{ 5, 7 }};

	const slice_matching_layout_plan plan(
		make_span(outputs),
		make_span(inputs),
		make_span(ranks),
		2,
		3,
		4,
		make_span(shift_inputs)
	);

	CHECK( plan.get_output_count() == 2 );
	CHECK( plan.get_element_size() == 6 );
	CHECK( plan.get_output_core_extents(0)[0] == 3 );
	CHECK( plan.get_output_core_strides(0)[0] == 1 );
	CHECK( plan.get_output_core_strides(1)[0] == 2 );
	CHECK( plan.get_output_operand(0) == 9 );
	CHECK( plan.get_output_operand(1) == 10 );
	CHECK( plan.get_element_operand() == 11 );
	CHECK( plan.get_index_operand(0) == 12 );

	CHECK( plan.get_kept_slice_layout().get_rank() == 0 );
	REQUIRE( plan.get_reduced_slice_layout().get_rank() == 1 );
	CHECK( plan.get_reduced_slice_layout().get_extents()[0] == 3 );
	CHECK( plan.get_reduced_slice_layout().get_strides(7)[0] == 2 );
	CHECK( plan.get_image_layout().get_strides(10)[0] == 6 );
	CHECK_FALSE( plan.reduces_images() );

	const auto &elements = plan.get_element_layout();
	REQUIRE( elements.get_number_of_operands() == 4 );
	REQUIRE( elements.get_rank() == 1 );
	CHECK( elements.get_extents()[0] == 5 );
	CHECK( elements.get_strides(0)[0] == 3 );
	CHECK( elements.get_strides(1)[0] == 3 );
	CHECK( elements.get_strides(2)[0] == 3 );
	CHECK( elements.get_strides(3)[0] == 6 );
}

TEST_CASE(
	"slice_matching_layout_plan should count one sample per element for "
	"an output without core axes",
	"[slice_matching_layout_plan]"
)
{
	const auto plan = make_plan(make_search_inputs());

	CHECK( plan.get_element_size() == 1 );
	CHECK( plan.get_output_core_extents(0).empty() );
}

TEST_CASE(
	"slice_matching_layout_plan should leave the axes of one element out of "
	"every group",
	"[slice_matching_layout_plan]"
)
{
	const descriptor_list inputs = {
		make_descriptor({ 1, 1 }),
		make_descriptor({ 1, 1, 4, 3 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 1, 3, 4 }),
		make_descriptor({ 2 }),
		make_descriptor({ 4 }),
		make_descriptor({ 3 })
	};

	const auto plan = make_plan(inputs);

	CHECK( plan.get_kept_slice_layout().get_rank() == 0 );
	CHECK( plan.get_reduced_slice_layout().get_rank() == 0 );
	CHECK( plan.get_image_layout().get_rank() == 0 );
	CHECK( plan.get_shift_layout().get_rank() == 0 );
	CHECK( plan.get_element_layout().get_rank() == 0 );
}

TEST_CASE(
	"slice_matching_layout_plan should reject batch axes that do not "
	"broadcast together",
	"[slice_matching_layout_plan]"
)
{
	auto inputs = make_search_inputs();
	inputs[5] = make_descriptor({ 4, 1, 1, 4 });

	CHECK_THROWS_AS( make_plan(inputs), broadcast_error );
}

TEST_CASE(
	"slice_matching_layout_plan should reject an operand with fewer axes "
	"than its core",
	"[slice_matching_layout_plan]"
)
{
	auto inputs = make_search_inputs();
	inputs[2] = make_descriptor({ 8, 5 });

	CHECK_THROWS_AS( make_plan(inputs), std::invalid_argument );
}

TEST_CASE(
	"slice_matching_layout_plan should tell whether several images add to "
	"one score",
	"[slice_matching_layout_plan]"
)
{
	SECTION( "a score per image" )
	{
		CHECK_FALSE( make_plan(make_search_inputs()).reduces_images() );
	}

	SECTION( "images that vary along slice axes alone" )
	{
		CHECK_FALSE( make_plan(make_tilt_inputs()).reduces_images() );
	}

	SECTION( "scores without the axis of the images" )
	{
		auto inputs = make_search_inputs();
		inputs[0] = make_descriptor({ 3, 2 });

		CHECK( make_plan(inputs).reduces_images() );
	}

	SECTION( "scores with one element along the axis of the images" )
	{
		auto inputs = make_search_inputs();
		inputs[0] = make_descriptor({ 1, 3, 2 });

		CHECK( make_plan(inputs).reduces_images() );
	}
}

TEST_CASE(
	"slice_matching_layout_plan should make an axis without elements one "
	"of the slices, whatever steps along it",
	"[slice_matching_layout_plan]"
)
{
	auto inputs = make_search_inputs();

	SECTION( "kept, of the transforms" )
	{
		inputs[0] = make_descriptor({ 5, 0, 2 });
		inputs[3] = make_descriptor({ 0, 1, 3, 4 });

		const auto plan = make_plan(inputs);

		CHECK( plan.get_kept_slice_layout().compute_element_count() == 0 );
		CHECK( plan.get_reduced_slice_layout().compute_element_count() == 1 );
		CHECK( plan.get_image_layout().compute_element_count() == 5 );
		CHECK( plan.get_shift_layout().compute_element_count() == 2 );
	}

	SECTION( "kept, of the images" )
	{
		inputs[0] = make_descriptor({ 0, 3, 2 });
		inputs[1] = make_descriptor({ 0, 1, 1, 4, 3 });
		inputs[5] = make_descriptor({ 0, 1, 1, 4 });

		const auto plan = make_plan(inputs);

		const auto &kept = plan.get_kept_slice_layout();
		REQUIRE( kept.get_rank() == 2 );
		CHECK( kept.compute_element_count() == 0 );
		CHECK( plan.get_image_layout().get_rank() == 0 );
		CHECK_FALSE( plan.reduces_images() );
	}

	SECTION( "reduced, of the transforms" )
	{
		inputs[0] = make_descriptor({ 5, 1, 2 });
		inputs[3] = make_descriptor({ 0, 1, 3, 4 });

		const auto plan = make_plan(inputs);

		CHECK( plan.get_kept_slice_layout().compute_element_count() == 1 );
		CHECK( plan.get_reduced_slice_layout().compute_element_count() == 0 );
		CHECK( plan.get_image_layout().compute_element_count() == 5 );
	}

	SECTION( "reduced, of the images" )
	{
		inputs[0] = make_descriptor({ 1, 3, 2 });
		inputs[1] = make_descriptor({ 0, 1, 1, 4, 3 });
		inputs[5] = make_descriptor({ 0, 1, 1, 4 });

		const auto plan = make_plan(inputs);

		CHECK( plan.get_kept_slice_layout().compute_element_count() == 3 );
		CHECK( plan.get_reduced_slice_layout().compute_element_count() == 0 );
		CHECK( plan.get_image_layout().get_rank() == 0 );
		CHECK_FALSE( plan.reduces_images() );
	}

	SECTION( "reduced, of the shifts" )
	{
		inputs[0] = make_descriptor({ 5, 3, 1 });
		inputs[4] = make_descriptor({ 0, 2 });

		const auto plan = make_plan(inputs);

		CHECK( plan.get_reduced_slice_layout().compute_element_count() == 0 );
		CHECK( plan.get_shift_layout().get_rank() == 0 );
	}
}

TEST_CASE(
	"slice_matching_layout_plan should give no element to an input that "
	"has none along an axis",
	"[slice_matching_layout_plan]"
)
{
	auto inputs = make_search_inputs();
	inputs[0] = make_descriptor({ 1, 3, 2 });
	inputs[1] = make_descriptor({ 0, 1, 1, 4, 3 });
	inputs[5] = make_descriptor({ 0, 1, 1, 4 });

	const auto plan = make_plan(inputs);

	CHECK( plan.get_input_layout(1).compute_element_count() == 0 );
	CHECK( plan.get_input_layout(5).compute_element_count() == 0 );
	CHECK( plan.get_input_layout(0).compute_element_count() == 6 );
	CHECK( plan.get_input_layout(3).compute_element_count() == 3 );
	CHECK( plan.get_input_layout(6).compute_element_count() == 1 );
}
