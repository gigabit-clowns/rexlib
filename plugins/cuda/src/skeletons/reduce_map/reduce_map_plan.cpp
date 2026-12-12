// SPDX-License-Identifier: GPL-3.0-only

#include "reduce_map_plan.hpp"

#include <rexlib/core/dispatch/reduce_map_layout_plan.hpp>

#include <vector>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The outputs, the inputs and then the statistics.
std::vector<std::size_t> make_map_element_sizes(
	span<const std::size_t> output_element_sizes,
	span<const std::size_t> input_element_sizes,
	std::size_t statistics_size
)
{
	std::vector<std::size_t> sizes(
		output_element_sizes.begin(),
		output_element_sizes.end()
	);
	sizes.insert(
		sizes.end(),
		input_element_sizes.begin(),
		input_element_sizes.end()
	);
	sizes.push_back(statistics_size);
	return sizes;
}

} // anonymous namespace

reduce_map_plan::reduce_map_plan(
	const reduce_map_layout_plan &layouts,
	span<const std::size_t> output_element_sizes,
	span<const std::size_t> input_element_sizes,
	std::size_t statistics_size
)
	: m_reduction_plan(
		layouts.get_reduction_layouts(),
		input_element_sizes,
		statistics_size,
		0
	)
	, m_map_layout(
		layouts.get_map_layout(),
		make_span(
			make_map_element_sizes(
				output_element_sizes,
				input_element_sizes,
				statistics_size
			)
		)
	)
	, m_block_count(layouts.get_block_count())
{
}

const reduction_plan& reduce_map_plan::get_reduction_plan() const noexcept
{
	return m_reduction_plan;
}

const kernel_layout& reduce_map_plan::get_map_layout() const noexcept
{
	return m_map_layout;
}

std::uint64_t reduce_map_plan::get_block_count() const noexcept
{
	return m_block_count;
}

} // namespace cuda
} // namespace rexlib
