// SPDX-License-Identifier: GPL-3.0-only

#include "accumulation_frame.hpp"

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/platform/assert.hpp>

#include <vector>

namespace rexlib
{
namespace cpu
{

batch_frame make_accumulation_frame(
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	span<const std::size_t> input_core_ranks
)
{
	REXLIB_ASSERT(output_descriptors.size() <= input_descriptors.size());
	REXLIB_ASSERT(input_descriptors.size() == input_core_ranks.size());

	const auto input_count = input_descriptors.size();
	const auto output_count = output_descriptors.size();
	std::vector<strided_layout> layouts;
	std::vector<std::size_t> core_ranks;
	layouts.reserve(input_count + output_count);
	core_ranks.reserve(input_count + output_count);
	for (std::size_t i = 0; i < input_count; ++i)
	{
		layouts.push_back(input_descriptors[i].get_layout());
		core_ranks.push_back(input_core_ranks[i]);
	}
	for (std::size_t i = 0; i < output_count; ++i)
	{
		layouts.push_back(output_descriptors[i].get_layout());
		core_ranks.push_back(input_core_ranks[i]);
	}

	return batch_frame(make_span(layouts), make_span(core_ranks));
}

} // namespace cpu
} // namespace rexlib
