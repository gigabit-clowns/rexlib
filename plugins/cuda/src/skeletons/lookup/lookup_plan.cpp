// SPDX-License-Identifier: GPL-3.0-only

#include "lookup_plan.hpp"

#include <rexlib/core/dispatch/lookup_layout_plan.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/strided_layout.hpp>

#include <stdexcept>

namespace rexlib
{
namespace cuda
{

namespace
{

/**
 * @brief Get the size in bytes of the elements of every operand of the
 * layout of a plan, a counter's being one byte.
 */
std::vector<std::size_t> get_element_sizes(
	const lookup_layout_plan &plan,
	span<const std::size_t> output_element_sizes,
	span<const std::size_t> input_element_sizes
)
{
	const auto operand_count =
		plan.get_layout().get_number_of_operands();
	const auto sized =
		output_element_sizes.size() + input_element_sizes.size();
	if (operand_count < sized)
	{
		throw std::invalid_argument(
			"lookup_plan: The plan has fewer operands than the outputs and "
			"the inputs."
		);
	}

	std::vector<std::size_t> sizes(
		output_element_sizes.begin(),
		output_element_sizes.end()
	);
	sizes.insert(
		sizes.end(),
		input_element_sizes.begin(),
		input_element_sizes.end()
	);
	sizes.resize(operand_count, 1);
	return sizes;
}

/**
 * @brief Make the core of an input from the one the plan split off.
 */
lookup_core make_lookup_core(
	const strided_layout &core,
	std::size_t element_size
)
{
	if (core.get_rank() > lookup_core::max_rank)
	{
		throw std::invalid_argument(
			"lookup_plan: The core of an input has more axes than a kernel "
			"looks up."
		);
	}

	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;
	core.get_extents(extents);
	core.get_strides(strides);

	lookup_core result;
	result.set_rank(extents.size());
	for (std::size_t axis = 0; axis < extents.size(); ++axis)
	{
		result.set_axis(
			axis,
			static_cast<std::int64_t>(extents[axis]),
			static_cast<std::int64_t>(strides[axis]) *
				static_cast<std::int64_t>(element_size)
		);
	}
	return result;
}

} // anonymous namespace

lookup_plan::lookup_plan(
	const lookup_layout_plan &plan,
	span<const std::size_t> output_element_sizes,
	span<const std::size_t> input_element_sizes
)
	: m_layout(
		plan.get_layout(),
		make_span(
			get_element_sizes(plan, output_element_sizes, input_element_sizes)
		)
	)
{
	m_cores.reserve(input_element_sizes.size());
	for (std::size_t input = 0; input < input_element_sizes.size(); ++input)
	{
		m_cores.push_back(
			make_lookup_core(
				plan.get_input_core(input),
				input_element_sizes[input]
			)
		);
	}
}

const kernel_layout& lookup_plan::get_layout() const noexcept
{
	return m_layout;
}

const lookup_core& lookup_plan::get_core(std::size_t input) const noexcept
{
	return m_cores[input];
}

} // namespace cuda
} // namespace rexlib
