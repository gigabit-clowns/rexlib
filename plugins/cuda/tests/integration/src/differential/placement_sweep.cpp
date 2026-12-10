// SPDX-License-Identifier: GPL-3.0-only

#include "placement_sweep.hpp"

#include <array>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

using placement_layout = operand_placement::layout;
using placement_memory = operand_placement::memory;

constexpr std::array<placement_layout, 7> all_layouts = {
	placement_layout::contiguous,
	placement_layout::strided,
	placement_layout::reversed,
	placement_layout::alternating,
	placement_layout::offset,
	placement_layout::transposed,
	placement_layout::broadcast,
};

/// Contiguous in device memory, where operands lie unless swept.
operand_placement make_baseline_placement() noexcept
{
	return operand_placement(
		placement_layout::contiguous,
		placement_memory::device
	);
}

/// Whether a placement applies to an operand, outputs never broadcast.
bool applies(
	const operand_placement &placement,
	const operand_specification &operand,
	bool is_output
)
{
	if (is_output && placement.get_layout() == placement_layout::broadcast)
	{
		return false;
	}

	return placement.applies_to(make_span(operand.get_shape()));
}

/// Every operand contiguous in device memory but one, which has a
/// placement of its own. Outputs come first in the numbering.
placement_assignment make_single_assignment(
	const differential_case &test,
	std::size_t operand,
	const operand_placement &placement
)
{
	const auto contiguous = make_baseline_placement();
	const auto output_count = test.get_outputs().size();

	std::vector<output_placement> outputs(
		output_count,
		output_placement::make_placed(contiguous)
	);
	std::vector<operand_placement> inputs(test.get_inputs().size(), contiguous);
	if (operand < output_count)
	{
		outputs[operand] = output_placement::make_placed(placement);
	}
	else
	{
		inputs[operand - output_count] = placement;
	}

	return placement_assignment(std::move(outputs), std::move(inputs));
}

std::size_t count_applying(
	const differential_case &test,
	const operand_placement &placement
)
{
	std::size_t result = 0;
	for (const auto &output : test.get_outputs())
	{
		result += applies(placement, output, true) ? 1 : 0;
	}
	for (const auto &input : test.get_inputs())
	{
		result += applies(placement, input, false) ? 1 : 0;
	}

	return result;
}

/// Extend the assignments with every choice for the outputs from one on,
/// given the choices of those before it.
void append_in_place_assignments(
	std::vector<placement_assignment> &result,
	const differential_case &test,
	const placement_assignment &uniform,
	std::vector<output_placement> &chosen,
	std::vector<bool> &written,
	bool is_in_place
)
{
	const auto outputs = test.get_outputs();
	const auto inputs = test.get_inputs();
	const auto output = chosen.size();
	if (output == outputs.size())
	{
		if (is_in_place)
		{
			const auto placements = uniform.get_inputs();
			result.emplace_back(
				chosen,
				std::vector<operand_placement>(
					placements.begin(),
					placements.end()
				)
			);
		}
		return;
	}

	for (std::size_t input = 0; input < inputs.size(); ++input)
	{
		const bool is_broadcast =
			uniform.get_inputs()[input].get_layout() ==
			placement_layout::broadcast;
		if (written[input] || is_broadcast || inputs[input] != outputs[output])
		{
			continue;
		}

		written[input] = true;
		chosen.push_back(output_placement::make_on_input(input));
		append_in_place_assignments(
			result,
			test,
			uniform,
			chosen,
			written,
			true
		);
		chosen.pop_back();
		written[input] = false;
	}

	chosen.push_back(uniform.get_outputs()[output]);
	append_in_place_assignments(
		result,
		test,
		uniform,
		chosen,
		written,
		is_in_place
	);
	chosen.pop_back();
}

} // anonymous namespace

placement_assignment make_uniform_assignment(
	const differential_case &test,
	const operand_placement &placement
)
{
	const operand_placement contiguous(
		placement_layout::contiguous,
		placement.get_memory()
	);

	std::vector<output_placement> outputs;
	for (const auto &output : test.get_outputs())
	{
		outputs.push_back(
			output_placement::make_placed(
				applies(placement, output, true) ? placement : contiguous
			)
		);
	}
	std::vector<operand_placement> inputs;
	for (const auto &input : test.get_inputs())
	{
		inputs.push_back(
			applies(placement, input, false) ? placement : contiguous
		);
	}

	return placement_assignment(std::move(outputs), std::move(inputs));
}

placement_assignment make_allocated_assignment(const differential_case &test)
{
	if (!test.are_outputs_deduced())
	{
		throw std::invalid_argument(
			"make_allocated_assignment: Expected a case whose outputs are "
			"deduced."
		);
	}

	return placement_assignment(
		std::vector<output_placement>(
			test.get_outputs().size(),
			output_placement::make_allocated()
		),
		std::vector<operand_placement>(
			test.get_inputs().size(),
			make_baseline_placement()
		)
	);
}

std::vector<placement_assignment> make_in_place_assignments(
	const differential_case &test,
	const operand_placement &placement
)
{
	const auto uniform = make_uniform_assignment(test, placement);

	std::vector<placement_assignment> result;
	std::vector<output_placement> chosen;
	std::vector<bool> written(test.get_inputs().size(), false);
	append_in_place_assignments(result, test, uniform, chosen, written, false);
	return result;
}

std::vector<placement_assignment> make_layout_sweep(
	const differential_case &test,
	span<const operand_placement::memory> memories
)
{
	std::vector<placement_assignment> result;
	if (test.are_outputs_deduced())
	{
		result.push_back(make_allocated_assignment(test));
	}
	result.push_back(
		make_uniform_assignment(
			test,
			make_baseline_placement()
		)
	);

	const auto outputs = test.get_outputs();
	const auto inputs = test.get_inputs();
	const auto output_count = outputs.size();
	const auto operand_count = output_count + inputs.size();
	for (const auto memory_kind : memories)
	{
		for (std::size_t operand = 0; operand < operand_count; ++operand)
		{
			const bool is_output = operand < output_count;
			const auto &specification = is_output ?
				outputs[operand] :
				inputs[operand - output_count];
			for (const auto layout_kind : all_layouts)
			{
				const operand_placement placement(layout_kind, memory_kind);
				const bool is_baseline =
					layout_kind == placement_layout::contiguous &&
					memory_kind == placement_memory::device;
				if (!is_baseline && applies(placement, specification, is_output))
				{
					result.push_back(
						make_single_assignment(test, operand, placement)
					);
				}
			}
		}
	}

	for (const auto memory_kind : memories)
	{
		for (const auto layout_kind : all_layouts)
		{
			const operand_placement placement(layout_kind, memory_kind);
			const bool is_baseline =
				layout_kind == placement_layout::contiguous &&
				memory_kind == placement_memory::device;
			if (!is_baseline && count_applying(test, placement) >= 2)
			{
				result.push_back(make_uniform_assignment(test, placement));
			}
		}
	}

	return result;
}

} // namespace cuda
} // namespace rexlib
