// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/operation/shape_rule/core_dimensions.hpp>
#include <rexlib/core/operation/shape_rule/extent_pivot.hpp>
#include <rexlib/core/operation/shape_rule/extent_slot.hpp>
#include <rexlib/core/operation/shape_rule/operand_shape_rule.hpp>
#include <rexlib/core/operation/shape_rule/trailing_core.hpp>
#include <rexlib/ops/rules/shape_rules.hpp>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

using offset_list_type = std::vector<std::ptrdiff_t>;

/// The core of an operand, as the plan hands it over.
struct plan_core
{
	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;

	std::size_t get_rank() const noexcept
	{
		return extents.size();
	}

	std::size_t get_extent(std::size_t axis) const noexcept
	{
		return extents[axis];
	}

	std::ptrdiff_t get_stride(std::size_t axis) const noexcept
	{
		return strides[axis];
	}
};

plan_core get_output_core(
	const batched_core_layout_plan &plan,
	std::size_t output
)
{
	const auto strides = plan.get_output_core_strides(output);
	return plan_core{
		plan.get_frame().get_core_extents(),
		std::vector<std::ptrdiff_t>(strides.begin(), strides.end())
	};
}

plan_core get_input_core(
	const batched_core_layout_plan &plan,
	std::size_t input
)
{
	const auto extents = plan.get_input_core_extents(input);
	const auto strides = plan.get_input_core_strides(input);
	return plan_core{
		std::vector<std::size_t>(extents.begin(), extents.end()),
		std::vector<std::ptrdiff_t>(strides.begin(), strides.end())
	};
}

operand_descriptor make_operand_descriptor(
	std::vector<std::size_t> extents,
	numerical_type data_type = numerical_type::float32
)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		data_type,
		nullptr
	);
}

/**
 * @brief Images, and a pair of coefficients per image: a core of their own.
 */
using affine_shape_rule = operand_shape_rule<
	type_list<extent_from_inputs<>, extent_from_inputs<>, extent_fixed<2>>,
	type_list<core_dimensions<axis_same_as<0>, axis_same_as<1>>>,
	type_list<
		core_dimensions<axis_same_as<0>, axis_same_as<1>>,
		core_dimensions<axis_same_as<2>>
	>,
	trailing_core
>;

span<const core_dimensions_descriptor> affine_cores() noexcept
{
	return shape_rule_descriptor_of<affine_shape_rule>::get()
		.get_input_cores();
}

const std::array<std::size_t, 1> core_images = {{ 0 }};

/**
 * @brief Images, and a volume of four axes per image: a core of its own
 * with more axes than a kernel of the skeleton takes.
 */
using four_axis_shape_rule = operand_shape_rule<
	type_list<
		extent_from_inputs<>,
		extent_from_inputs<>,
		extent_from_inputs<>,
		extent_from_inputs<>,
		extent_from_inputs<>,
		extent_from_inputs<>
	>,
	type_list<core_dimensions<axis_same_as<0>, axis_same_as<1>>>,
	type_list<
		core_dimensions<axis_same_as<0>, axis_same_as<1>>,
		core_dimensions<
			axis_same_as<2>,
			axis_same_as<3>,
			axis_same_as<4>,
			axis_same_as<5>
		>
	>,
	trailing_core
>;

/**
 * @brief The offsets of every operand at every position of a layout, in
 * row-major order over its own axes.
 */
std::vector<offset_list_type> enumerate_offsets(const joint_layout &layout)
{
	const auto extents = layout.get_extents();
	const auto operand_count = layout.get_number_of_operands();

	std::vector<offset_list_type> result;
	std::vector<std::size_t> index(extents.size(), 0);
	for (std::size_t n = 0; n < layout.compute_element_count(); ++n)
	{
		offset_list_type offsets;
		for (std::size_t op = 0; op < operand_count; ++op)
		{
			const auto strides = layout.get_strides(op);
			auto offset = layout.get_offset(op);
			for (std::size_t axis = 0; axis < extents.size(); ++axis)
			{
				offset += static_cast<std::ptrdiff_t>(index[axis]) *
					strides[axis];
			}
			offsets.push_back(offset);
		}
		result.push_back(offsets);

		for (std::size_t axis = extents.size(); axis > 0; --axis)
		{
			if (++index[axis - 1] < extents[axis - 1])
			{
				break;
			}
			index[axis - 1] = 0;
		}
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"batched_core_layout_plan should place an input with a core of its own "
	"once per batch element, and count over the core of the outputs",
	"[batched_core_layout_plan]"
)
{
	// Two images of 8 by 5, each with a pair of coefficients.
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 2, 8, 5 })
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		make_operand_descriptor({ 2, 8, 5 }),
		make_operand_descriptor({ 2, 2 })
	}};

	const batched_core_layout_plan plan(
		make_trailing_core_frame({ 2, 8, 5 }, 2),
		make_span(outputs),
		make_span(inputs),
		affine_cores(),
		core_placement::trailing,
		make_span(core_images),
		batched_core_indexing::linear
	);

	CHECK( plan.get_batch_count() == 2 );
	CHECK( plan.get_core_count() == 40 );

	// The images carry the core of the outputs.
	const auto images = get_input_core(plan, 0);
	REQUIRE( images.get_rank() == 2 );
	CHECK( images.get_extent(0) == 8 );
	CHECK( images.get_extent(1) == 5 );
	CHECK( images.get_stride(0) == 5 );
	CHECK( images.get_stride(1) == 1 );

	const auto coefficients = get_input_core(plan, 1);
	REQUIRE( coefficients.get_rank() == 1 );
	CHECK( coefficients.get_extent(0) == 2 );
	CHECK( coefficients.get_stride(0) == 1 );

	// The output, both inputs and the batch part of the counter.
	const auto batch = enumerate_offsets(plan.get_batch_layout());
	REQUIRE( batch.size() == 2 );
	CHECK( batch[0] == offset_list_type{ 0, 0, 0, 0 } );
	CHECK( batch[1] == offset_list_type{ 40, 40, 2, 0 } );

	// The output, the images and the core part of the counter.
	const auto map = enumerate_offsets(plan.get_core_layout());
	REQUIRE( map.size() == 40 );
	for (std::size_t i = 0; i < map.size(); ++i)
	{
		const auto position = static_cast<std::ptrdiff_t>(i);
		CHECK( map[i] == offset_list_type{ position, position, position } );
	}
}

TEST_CASE(
	"batched_core_layout_plan should add the coordinates of an element within "
	"the core to the core layout",
	"[batched_core_layout_plan]"
)
{
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 3, 4, 3 })
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		make_operand_descriptor({ 3, 4, 3 }),
		make_operand_descriptor({ 3, 2 })
	}};

	const batched_core_layout_plan plan(
		make_trailing_core_frame({ 3, 4, 3 }, 2),
		make_span(outputs),
		make_span(inputs),
		affine_cores(),
		core_placement::trailing,
		make_span(core_images),
		batched_core_indexing::per_core_axis
	);

	// The output and the inputs: no counter in the batch layout.
	CHECK( plan.get_batch_layout().get_number_of_operands() == 3 );
	// The output and the images, then one index operand per core axis.
	CHECK( plan.get_core_layout().get_number_of_operands() == 4 );
	CHECK( plan.get_core_layout().compute_element_count() == 12 );
}

TEST_CASE(
	"batched_core_layout_plan should broadcast a core input without core axes "
	"against the core",
	"[batched_core_layout_plan]"
)
{
	// Images of 4 by 5, and one value per image walked with the core.
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 2, 4, 5 })
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		make_operand_descriptor({ 2, 4, 5 }),
		make_operand_descriptor({ 2 })
	}};
	const auto cores =
		shape_rule_descriptor_of<ops::keyed_axiswise_shape_rule>::get()
			.get_input_cores();
	const std::array<std::size_t, 2> mapped = {{ 0, 1 }};
	const std::vector<std::size_t> axes = { 1, 2 };

	const batched_core_layout_plan plan(
		core_frame({ 2, 4, 5 }, make_span(axes)),
		make_span(outputs),
		make_span(inputs),
		cores,
		core_placement::named,
		make_span(mapped),
		batched_core_indexing::none
	);

	const auto batch = enumerate_offsets(plan.get_batch_layout());
	REQUIRE( batch.size() == 2 );
	CHECK( batch[1] == offset_list_type{ 20, 20, 1 } );

	// The output, then both inputs; the second is the same at every element.
	const auto map = enumerate_offsets(plan.get_core_layout());
	REQUIRE( map.size() == 20 );
	for (std::size_t i = 0; i < map.size(); ++i)
	{
		const auto position = static_cast<std::ptrdiff_t>(i);
		CHECK( map[i] == offset_list_type{ position, position, 0 } );
	}
}

TEST_CASE(
	"batched_core_layout_plan should reject a missing output, mismatched "
	"cores and an input with a core of its own led by a run",
	"[batched_core_layout_plan]"
)
{
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 4, 5 })
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		make_operand_descriptor({ 4, 5 }),
		make_operand_descriptor({})
	}};
	const auto cores =
		shape_rule_descriptor_of<ops::keyed_axiswise_shape_rule>::get()
			.get_input_cores();
	const std::array<std::size_t, 1> mapped = {{ 0 }};
	const std::vector<std::size_t> axes = { 1 };

	CHECK_THROWS_AS(
		batched_core_layout_plan(
			core_frame({ 4, 5 }, make_span(axes)),
			span<const operand_descriptor>(),
			make_span(inputs),
			cores,
			core_placement::named,
			make_span(mapped),
			batched_core_indexing::none
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		batched_core_layout_plan(
			core_frame({ 4, 5 }, make_span(axes)),
			make_span(outputs),
			make_span(inputs),
			make_span(cores.data(), 1),
			core_placement::named,
			make_span(mapped),
			batched_core_indexing::none
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		batched_core_layout_plan(
			core_frame({ 4, 5 }, make_span(axes)),
			make_span(outputs),
			make_span(inputs),
			cores,
			core_placement::named,
			span<const std::size_t>(),
			batched_core_indexing::none
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"batched_core_layout_plan should give every operand of a matrix product "
	"the core of its trailing axes",
	"[batched_core_layout_plan]"
)
{
	// Seven products of a 2 by 3 matrix and one 3 by 4 matrix.
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 7, 2, 4 })
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		make_operand_descriptor({ 7, 2, 3 }),
		make_operand_descriptor({ 3, 4 })
	}};
	const auto cores =
		shape_rule_descriptor_of<ops::matrix_multiply_shape_rule>::get()
			.get_input_cores();

	const batched_core_layout_plan plan(
		make_trailing_core_frame({ 7, 2, 4 }, 2),
		make_span(outputs),
		make_span(inputs),
		cores,
		core_placement::trailing,
		span<const std::size_t>(),
		batched_core_indexing::none
	);

	CHECK( plan.get_batch_count() == 7 );

	const auto output = get_output_core(plan, 0);
	REQUIRE( output.get_rank() == 2 );
	CHECK( output.get_extent(0) == 2 );
	CHECK( output.get_extent(1) == 4 );
	CHECK( output.get_stride(0) == 4 );
	CHECK( output.get_stride(1) == 1 );

	const auto left = get_input_core(plan, 0);
	REQUIRE( left.get_rank() == 2 );
	CHECK( left.get_extent(0) == 2 );
	CHECK( left.get_extent(1) == 3 );
	CHECK( left.get_stride(0) == 3 );
	CHECK( left.get_stride(1) == 1 );

	const auto right = get_input_core(plan, 1);
	REQUIRE( right.get_rank() == 2 );
	CHECK( right.get_extent(0) == 3 );
	CHECK( right.get_extent(1) == 4 );

	// The output and the left operand move with the batch. The right one
	// is the same at every batch element.
	const auto batch = enumerate_offsets(plan.get_batch_layout());
	REQUIRE( batch.size() == 7 );
	CHECK( batch[1] == offset_list_type{ 8, 6, 0 } );
	CHECK( batch[6] == offset_list_type{ 48, 36, 0 } );
}

TEST_CASE(
	"batched_core_layout_plan should take a named core axis out of every "
	"operand carrying it",
	"[batched_core_layout_plan]"
)
{
	// Vectors of three components along the middle axis.
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 5, 3, 2 })
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		make_operand_descriptor({ 5, 3, 2 }),
		make_operand_descriptor({ 5, 3, 2 })
	}};
	const auto cores =
		shape_rule_descriptor_of<ops::cross_product_shape_rule>::get()
			.get_input_cores();
	const std::array<std::size_t, 2> core_inputs = {{ 0, 1 }};
	const std::vector<std::size_t> axes = { 1 };

	const batched_core_layout_plan plan(
		core_frame({ 5, 3, 2 }, make_span(axes)),
		make_span(outputs),
		make_span(inputs),
		cores,
		core_placement::named,
		make_span(core_inputs),
		batched_core_indexing::none
	);

	CHECK( plan.get_batch_count() == 10 );
	CHECK( plan.get_core_count() == 3 );

	const auto output = get_output_core(plan, 0);
	REQUIRE( output.get_rank() == 1 );
	CHECK( output.get_extent(0) == 3 );
	CHECK( output.get_stride(0) == 2 );

	const auto left = get_input_core(plan, 0);
	REQUIRE( left.get_rank() == 1 );
	CHECK( left.get_extent(0) == 3 );
	CHECK( left.get_stride(0) == 2 );

	CHECK( plan.get_output_core_strides(0).size() == 1 );
	CHECK( plan.get_input_core_extents(1).size() == 1 );
	CHECK( plan.get_input_core_strides(1)[0] == 2 );
}

TEST_CASE(
	"batched_core_layout_plan should count the position of every element "
	"among those sharing the inputs with a core of their own",
	"[batched_core_layout_plan]"
)
{
	// The image axes are 0 and 2, so the batch axis lies between them. The
	// key has no core axes: it is one value per batch element, or one for
	// all of them.
	const std::vector<std::size_t> frame = { 5, 3, 4 };
	const std::vector<std::size_t> axes = { 0, 2 };
	const auto key_extents = GENERATE(
		std::vector<std::size_t>{},
		std::vector<std::size_t>{ 1 },
		std::vector<std::size_t>{ 3 }
	);
	const bool shared_key = key_extents.empty() || key_extents[0] == 1;

	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor(frame)
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		make_operand_descriptor(frame),
		make_operand_descriptor(key_extents, numerical_type::uint64)
	}};
	const auto cores =
		shape_rule_descriptor_of<ops::keyed_axiswise_shape_rule>::get()
			.get_input_cores();

	const batched_core_layout_plan plan(
		core_frame(frame, make_span(axes)),
		make_span(outputs),
		make_span(inputs),
		cores,
		core_placement::named,
		make_span(core_images),
		batched_core_indexing::linear
	);

	// The batch layout holds output, value, key and counter, the core
	// layout output, value and counter.
	const auto batch = enumerate_offsets(plan.get_batch_layout());
	const auto core = enumerate_offsets(plan.get_core_layout());
	REQUIRE( batch.size() == 3 );
	REQUIRE( core.size() == 20 );

	std::size_t visited = 0;
	for (const auto &outer : batch)
	{
		for (const auto &inner : core)
		{
			const auto element = outer[0] + inner[0];
			const auto i0 = element / 12;
			const auto i1 = (element / 4) % 3;
			const auto i2 = element % 4;
			const auto expected = shared_key
				? element
				: i0 * 4 + i2;

			CHECK( outer[3] + inner[2] == expected );
			CHECK( outer[1] + inner[1] == element );
			CHECK( outer[2] == (shared_key ? 0 : i1) );
			++visited;
		}
	}
	CHECK( visited == 60 );
}

TEST_CASE(
	"batched_core_layout_plan should take a core of its own from the named "
	"axis",
	"[batched_core_layout_plan]"
)
{
	// Lines of seven values along the middle axis, three positions each.
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 5, 3, 2 })
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		make_operand_descriptor({ 5, 7, 2 }),
		make_operand_descriptor({ 5, 3, 2 }, numerical_type::int64)
	}};
	const auto &rule =
		shape_rule_descriptor_of<ops::indexed_axis_shape_rule>::get();
	const std::array<std::size_t, 1> core_positions = {{ 1 }};
	const std::vector<std::size_t> axes = { 1 };

	const batched_core_layout_plan plan(
		core_frame({ 5, 3, 2 }, make_span(axes)),
		make_span(outputs),
		make_span(inputs),
		rule.get_input_cores(),
		rule.get_placement(),
		make_span(core_positions),
		batched_core_indexing::none
	);

	CHECK( plan.get_batch_count() == 10 );
	CHECK( plan.get_core_count() == 3 );

	const auto values = get_input_core(plan, 0);
	REQUIRE( values.get_rank() == 1 );
	CHECK( values.get_extent(0) == 7 );
	CHECK( values.get_stride(0) == 2 );

	const auto positions = get_input_core(plan, 1);
	REQUIRE( positions.get_rank() == 1 );
	CHECK( positions.get_extent(0) == 3 );
	CHECK( positions.get_stride(0) == 2 );

	// The output, the values and the positions at each batch element: the
	// element (i, k) of the axes that are not named.
	const auto batch = enumerate_offsets(plan.get_batch_layout());
	REQUIRE( batch.size() == 10 );
	for (const auto &offsets : batch)
	{
		const auto i = offsets[0] / 6;
		const auto k = offsets[0] % 6;
		CHECK( k < 2 );
		CHECK( offsets[1] == 14 * i + k );
		CHECK( offsets[2] == offsets[0] );
	}

	// The output and the positions walk the core; the values do not.
	CHECK( plan.get_core_layout().get_number_of_operands() == 2 );
}

TEST_CASE(
	"batched_core_layout_plan should broadcast the other axes of an input "
	"with a core of its own on the named axis",
	"[batched_core_layout_plan]"
)
{
	// One line of seven values for every batch element.
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 5, 3, 2 })
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		make_operand_descriptor({ 7, 1 }),
		make_operand_descriptor({ 5, 3, 2 }, numerical_type::int64)
	}};
	const auto &rule =
		shape_rule_descriptor_of<ops::indexed_axis_shape_rule>::get();
	const std::array<std::size_t, 1> core_positions = {{ 1 }};
	const std::vector<std::size_t> axes = { 1 };

	const batched_core_layout_plan plan(
		core_frame({ 5, 3, 2 }, make_span(axes)),
		make_span(outputs),
		make_span(inputs),
		rule.get_input_cores(),
		rule.get_placement(),
		make_span(core_positions),
		batched_core_indexing::none
	);

	const auto values = get_input_core(plan, 0);
	REQUIRE( values.get_rank() == 1 );
	CHECK( values.get_extent(0) == 7 );
	CHECK( values.get_stride(0) == 1 );

	const auto batch = enumerate_offsets(plan.get_batch_layout());
	REQUIRE( batch.size() == 10 );
	for (const auto &offsets : batch)
	{
		CHECK( offsets[1] == 0 );
	}
}

TEST_CASE(
	"batched_core_layout_plan should reject an input whose core of its own "
	"does not reach the named axis",
	"[batched_core_layout_plan]"
)
{
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 5, 3, 2 })
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		make_operand_descriptor({ 2 }),
		make_operand_descriptor({ 5, 3, 2 }, numerical_type::int64)
	}};
	const auto &rule =
		shape_rule_descriptor_of<ops::indexed_axis_shape_rule>::get();
	const std::array<std::size_t, 1> core_positions = {{ 1 }};
	const std::vector<std::size_t> axes = { 1 };

	CHECK_THROWS_AS(
		batched_core_layout_plan(
			core_frame({ 5, 3, 2 }, make_span(axes)),
			make_span(outputs),
			make_span(inputs),
			rule.get_input_cores(),
			rule.get_placement(),
			make_span(core_positions),
			batched_core_indexing::none
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"batched_core_layout_plan should reject an input with a core of its own "
	"of more than three axes",
	"[batched_core_layout_plan]"
)
{
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 4, 3, 5 })
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		make_operand_descriptor({ 4, 3, 5 }),
		make_operand_descriptor({ 4, 2, 2, 2, 2 })
	}};

	CHECK_THROWS_AS(
		batched_core_layout_plan(
			make_trailing_core_frame({ 4, 3, 5 }, 2),
			make_span(outputs),
			make_span(inputs),
			shape_rule_descriptor_of<four_axis_shape_rule>::get()
				.get_input_cores(),
			core_placement::trailing,
			make_span(core_images),
			batched_core_indexing::none
		),
		std::invalid_argument
	);
}
