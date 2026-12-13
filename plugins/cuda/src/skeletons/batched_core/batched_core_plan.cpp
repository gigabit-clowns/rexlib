// SPDX-License-Identifier: GPL-3.0-only

#include "batched_core_plan.hpp"

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/layout/joint_layout.hpp>

#include <stdexcept>
#include <vector>

namespace rexlib
{
namespace cuda
{

namespace
{

/**
 * @brief Get the size in bytes of the elements of every operand of the
 * batch layout of a plan, which holds the outputs and the inputs alone.
 */
std::vector<std::size_t> get_element_sizes(
	const batched_core_layout_plan &plan,
	span<const std::size_t> output_element_sizes,
	span<const std::size_t> input_element_sizes
)
{
	const auto operand_count =
		plan.get_batch_layout().get_number_of_operands();
	if (operand_count !=
		output_element_sizes.size() + input_element_sizes.size())
	{
		throw std::invalid_argument(
			"batched_core_plan: The batch layout of the plan does not hold "
			"exactly the outputs and the inputs."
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
	return sizes;
}

} // anonymous namespace

batched_core_plan::batched_core_plan(
	const batched_core_layout_plan &plan,
	span<const std::size_t> output_element_sizes,
	span<const std::size_t> input_element_sizes
)
	: m_layout(
		plan.get_batch_layout(),
		make_span(
			get_element_sizes(plan, output_element_sizes, input_element_sizes)
		)
	)
{
	const auto core_extents = plan.get_frame().get_core_extents();

	m_output_cores.reserve(output_element_sizes.size());
	for (std::size_t output = 0; output < output_element_sizes.size();
		++output)
	{
		m_output_cores.push_back(
			make_device_core(
				make_span(core_extents),
				plan.get_output_core_strides(output),
				output_element_sizes[output]
			)
		);
	}

	m_input_cores.reserve(input_element_sizes.size());
	for (std::size_t input = 0; input < input_element_sizes.size(); ++input)
	{
		m_input_cores.push_back(
			make_device_core(
				plan.get_input_core_extents(input),
				plan.get_input_core_strides(input),
				input_element_sizes[input]
			)
		);
	}
}

const kernel_layout& batched_core_plan::get_layout() const noexcept
{
	return m_layout;
}

const device_core& batched_core_plan::get_output_core(
	std::size_t output
) const noexcept
{
	return m_output_cores[output];
}

const device_core& batched_core_plan::get_input_core(
	std::size_t input
) const noexcept
{
	return m_input_cores[input];
}

} // namespace cuda
} // namespace rexlib
