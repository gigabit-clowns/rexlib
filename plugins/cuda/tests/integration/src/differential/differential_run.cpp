// SPDX-License-Identifier: GPL-3.0-only

#include "differential_run.hpp"

#include "operand_placement.hpp"
#include "placed_operand.hpp"
#include "tolerance.hpp"
#include "value_drawer.hpp"

#include <rexlib/core/dispatch/execute.hpp>
#include <rexlib/core/exceptions/unsupported_operation_error.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>

#include <exception>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Run a case on a context, and give its outputs.
std::vector<placed_operand> execute_on(
	const differential_case &test,
	const placement_assignment &assignment,
	const std::vector<array> &values,
	const execution_context &context,
	const execution_context &host_context
)
{
	const auto inputs = test.get_inputs();
	std::vector<placed_operand> placed_inputs;
	placed_inputs.reserve(inputs.size());
	for (std::size_t i = 0; i < inputs.size(); ++i)
	{
		placed_inputs.emplace_back(
			values[i],
			make_span(inputs[i].get_shape()),
			assignment.get_inputs()[i],
			context,
			host_context
		);
	}

	const auto outputs = test.get_outputs();
	const auto output_placements = assignment.get_outputs();
	std::vector<std::optional<placed_operand>> placed_outputs;
	std::vector<array> output_views;
	for (std::size_t i = 0; i < outputs.size(); ++i)
	{
		const auto &placement = output_placements[i];
		if (placement.is_allocated())
		{
			placed_outputs.emplace_back();
			output_views.emplace_back();
			continue;
		}
		if (placement.is_on_input())
		{
			auto &input = placed_inputs[placement.get_input()];
			placed_outputs.emplace_back();
			output_views.push_back(input.get_view().share());
			continue;
		}

		placed_outputs.emplace_back(
			std::in_place,
			outputs[i].get_data_type(),
			make_span(outputs[i].get_shape()),
			placement.get_placement(),
			context,
			host_context
		);
		output_views.push_back(placed_outputs.back()->get_view().share());
	}

	std::vector<const_array_ref> input_views;
	for (const auto &input : placed_inputs)
	{
		input_views.emplace_back(input.get_view());
	}

	execute(
		test.get_operation(),
		make_span(output_views),
		make_span(input_views),
		context
	);

	std::vector<placed_operand> result;
	for (std::size_t i = 0; i < outputs.size(); ++i)
	{
		const auto &placement = output_placements[i];
		if (placement.is_on_input())
		{
			result.push_back(std::move(placed_inputs[placement.get_input()]));
		}
		else if (placed_outputs[i])
		{
			result.push_back(std::move(*placed_outputs[i]));
		}
		else
		{
			result.emplace_back(std::move(output_views[i]));
		}
	}

	return result;
}

/// The inputs of a case as the operation took them, on the host: the drawn
/// values, but for a broadcast input, the view that repeats them.
std::vector<array> make_input_views(
	const differential_case &test,
	const placement_assignment &assignment,
	std::vector<array> &values
)
{
	const auto inputs = test.get_inputs();
	const auto placements = assignment.get_inputs();
	std::vector<array> result;
	result.reserve(inputs.size());
	for (std::size_t i = 0; i < inputs.size(); ++i)
	{
		const auto &placement = placements[i];
		result.push_back(
			placement.get_layout() == operand_placement::layout::broadcast ?
				placement.make_view(values[i], make_span(inputs[i].get_shape())) :
				values[i].share()
		);
	}

	return result;
}

/// The distance allowed to each element of an output, under a bound on the
/// distance of each element; none otherwise.
std::vector<double> measure_distances(
	const tolerance &bound,
	const std::vector<array> &input_views
)
{
	if (!bound.is_within_distances())
	{
		return std::vector<double>();
	}

	std::vector<const_array_ref> inputs;
	inputs.reserve(input_views.size());
	for (const auto &view : input_views)
	{
		inputs.emplace_back(view);
	}

	return bound.measure_distances(make_span(inputs));
}

void check_assignment(
	const differential_case &test,
	const placement_assignment &assignment
)
{
	const auto outputs = assignment.get_outputs();
	if (
		outputs.size() != test.get_outputs().size() ||
		assignment.get_inputs().size() != test.get_inputs().size()
	)
	{
		throw std::invalid_argument(
			"differential_run::run: Expected a placement for every operand."
		);
	}

	for (std::size_t i = 0; i < outputs.size(); ++i)
	{
		if (outputs[i].is_allocated() && !test.are_outputs_deduced())
		{
			throw std::invalid_argument(
				"differential_run::run: Expected a placement for every "
				"output the case gave."
			);
		}
		if (
			outputs[i].is_on_input() &&
			test.get_inputs()[outputs[i].get_input()] != test.get_outputs()[i]
		)
		{
			throw std::invalid_argument(
				"differential_run::run: Expected an output on an input of "
				"its type and extents."
			);
		}
	}
}

} // anonymous namespace

differential_run::differential_run(
	execution_context reference,
	execution_context subject
)
	: m_reference(std::move(reference))
	, m_subject(std::move(subject))
{
}

differential_outcome differential_run::run(
	const differential_case &test,
	const placement_assignment &assignment,
	std::uint64_t seed
) const
{
	check_assignment(test, assignment);

	value_drawer drawer(seed);
	const auto inputs = test.get_inputs();
	std::vector<array> values;
	for (std::size_t i = 0; i < inputs.size(); ++i)
	{
		const auto extents = assignment.get_inputs()[i].get_value_extents(
			make_span(inputs[i].get_shape())
		);
		values.push_back(
			drawer.draw(
				inputs[i].get_data_type(),
				make_span(extents),
				test.get_domains()[i],
				m_reference
			)
		);
		if (const auto &preparation = test.get_preparation(i))
		{
			auto prepared = preparation(values.back(), m_reference);
			std::vector<std::size_t> prepared_extents;
			prepared.get_descriptor().get_layout().get_extents(
				prepared_extents
			);
			if (
				prepared.get_descriptor().get_data_type() !=
					inputs[i].get_data_type() ||
				prepared_extents != extents
			)
			{
				return differential_outcome::make_failed(
					"the preparation of an input changed its type or extents"
				);
			}
			values.back() = std::move(prepared);
		}
	}

	std::vector<placed_operand> expected;
	bool reference_supported = true;
	try
	{
		expected = execute_on(test, assignment, values, m_reference, m_reference);
	}
	catch (const unsupported_operation_error&)
	{
		reference_supported = false;
	}
	catch (const std::exception &error)
	{
		return differential_outcome::make_failed(
			std::string("the reference threw: ") + error.what()
		);
	}

	std::vector<placed_operand> actual;
	try
	{
		actual = execute_on(test, assignment, values, m_subject, m_reference);
	}
	catch (const unsupported_operation_error &error)
	{
		if (!reference_supported)
		{
			return differential_outcome::make_unsupported();
		}
		return differential_outcome::make_failed(
			std::string("the subject has no program where the reference has: ")
			+ error.what()
		);
	}
	catch (const std::exception &error)
	{
		return differential_outcome::make_failed(
			std::string("the subject threw: ") + error.what()
		);
	}
	if (!reference_supported)
	{
		return differential_outcome::make_failed(
			"the subject ran an operation the reference has no program for"
		);
	}

	const auto outputs = test.get_outputs();
	std::vector<comparison_report> reports;
	try
	{
		const auto input_views = make_input_views(test, assignment, values);
		const auto tolerances = test.get_tolerances();
		for (std::size_t i = 0; i < outputs.size(); ++i)
		{
			const auto &bound = tolerances[i];
			const auto expected_bytes = expected[i].read_base(m_reference);
			const auto actual_bytes = actual[i].read_base(m_subject);
			const auto positions = expected[i].list_view_positions();
			const auto distances = measure_distances(bound, input_views);
			reports.emplace_back(
				outputs[i].get_data_type(),
				bound,
				make_span(expected_bytes),
				make_span(actual_bytes),
				make_span(positions),
				make_span(distances)
			);
		}
	}
	catch (const std::exception &error)
	{
		return differential_outcome::make_failed(
			std::string("reading the outputs threw: ") + error.what()
		);
	}

	return differential_outcome::make_compared(std::move(reports));
}

} // namespace cuda
} // namespace rexlib
