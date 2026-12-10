// SPDX-License-Identifier: GPL-3.0-only

#include "check_elementwise_agreement.hpp"

#include <catch2/catch_test_macros.hpp>

#include "../differential/check_agreement.hpp"
#include "../differential/differential_case.hpp"
#include "../differential/notable_case.hpp"
#include "../differential/operand_placement.hpp"
#include "../differential/placement_assignment.hpp"
#include "../differential/placement_sweep.hpp"
#include "../differential/value_domain.hpp"
#include "elementwise_input_kind.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cuda
{

namespace
{

using placement_layout = operand_placement::layout;
using placement_memory = operand_placement::memory;
using shape_type = elementwise_subject::shape_type;

/// The memories of the device's context; an elementwise operation does not
/// reach the CPU's.
const std::vector<placement_memory> device_memories = {
	placement_memory::device,
	placement_memory::host,
};

/// The extents of the inputs of the cases that sweep the layouts: no axes,
/// no elements, three axes and, with several inputs, each one in turn
/// broadcast along an axis and against a single element, which a kernel
/// walks as one axis.
std::vector<std::vector<shape_type>> make_swept_shapes(
	std::size_t input_count
)
{
	std::vector<std::vector<shape_type>> result;
	for (const auto &shape : { shape_type{}, { 0, 4 }, { 4, 3, 5 } })
	{
		result.emplace_back(input_count, shape);
	}
	if (input_count < 2)
	{
		return result;
	}

	for (const auto &narrow : { shape_type{ 5 }, shape_type{} })
	{
		for (std::size_t i = 0; i < input_count; ++i)
		{
			std::vector<shape_type> wide(input_count, shape_type{ 3, 5 });
			std::vector<shape_type> lone(input_count, narrow);
			wide[i] = narrow;
			lone[i] = { 3, 5 };
			result.push_back(std::move(wide));
			if (input_count > 2)
			{
				result.push_back(std::move(lone));
			}
		}
	}

	return result;
}

/// Compare the operations over the notable values of the types whose
/// notable values each of them sets apart, or of the others.
void check_notable_values(
	const differential_run &runner,
	span<const elementwise_subject> subjects,
	bool excepted
)
{
	std::uint64_t seed = 1;
	for (const auto &subject : subjects)
	{
		INFO( subject.get_name() );
		std::vector<numerical_type> types;
		for (const auto type : subject.list_admitted_types())
		{
			if (subject.excepts_notable_values_of(type) == excepted)
			{
				types.push_back(type);
			}
		}
		if (excepted && types.empty())
		{
			continue;
		}

		std::size_t compared = 0;
		for (const auto &kind : subject.list_input_kinds(make_span(types)))
		{
			// What the operation defines of the notable values.
			auto domains = kind.domains;
			for (auto &domain : domains)
			{
				domain = value_domain::make_notable().intersect(domain);
			}
			const auto test = make_notable_case(
				subject.get_operation(),
				make_span(kind.input_types),
				std::move(domains),
				subject.make_tolerances(kind.type)
			);
			const std::vector<placement_assignment> assignments = {
				make_uniform_assignment(
					test,
					operand_placement(
						placement_layout::contiguous,
						placement_memory::device
					)
				),
			};

			compared += check_agreement(
				runner,
				test,
				make_span(assignments),
				seed
			);
			seed += assignments.size();
		}

		CHECK( compared > 0 );
	}
}

} // anonymous namespace

void check_agreement_across_layouts(
	const differential_run &runner,
	span<const elementwise_subject> subjects
)
{
	std::uint64_t seed = 1;
	for (const auto &subject : subjects)
	{
		INFO( subject.get_name() );
		const auto types = subject.list_admitted_types();
		CHECK( types.size() == subject.get_admitted_type_count() );

		std::size_t compared = 0;
		for (const auto &kind : subject.list_input_kinds(make_span(types)))
		{
			for (const auto &shapes :
				make_swept_shapes(subject.get_input_count()))
			{
				const auto test = subject.make_case(kind, shapes);
				const auto assignments =
					make_layout_sweep(test, make_span(device_memories));

				compared += check_agreement(
					runner,
					test,
					make_span(assignments),
					seed
				);
				seed += assignments.size();
			}
		}

		CHECK( compared > 0 );
	}
}

void check_agreement_into_larger_outputs(
	const differential_run &runner,
	span<const elementwise_subject> subjects
)
{
	std::uint64_t seed = 1;
	for (const auto &subject : subjects)
	{
		INFO( subject.get_name() );
		const auto types = subject.list_sampled_types();

		std::size_t compared = 0;
		for (const auto &kind : subject.list_input_kinds(make_span(types)))
		{
			// The outputs the operation deduces for inputs of the larger
			// extents, given to it with inputs of the smaller ones.
			const auto deduced = subject.make_case(kind, shape_type{ 3, 5 });
			const auto outputs = deduced.get_outputs();
			std::vector<operand_specification> inputs;
			for (const auto input_type : kind.input_types)
			{
				inputs.emplace_back(shape_type{ 5 }, input_type);
			}
			const differential_case test(
				subject.get_operation(),
				std::vector<operand_specification>(
					outputs.begin(),
					outputs.end()
				),
				std::move(inputs),
				kind.domains,
				subject.make_tolerances(kind.type)
			);
			const std::vector<placement_assignment> assignments = {
				make_uniform_assignment(
					test,
					operand_placement(
						placement_layout::contiguous,
						placement_memory::device
					)
				),
				make_uniform_assignment(
					test,
					operand_placement(
						placement_layout::strided,
						placement_memory::host
					)
				),
			};

			compared += check_agreement(
				runner,
				test,
				make_span(assignments),
				seed
			);
			seed += assignments.size();
		}

		CHECK( compared > 0 );
	}
}

void check_agreement_on_large_arrays(
	const differential_run &runner,
	span<const elementwise_subject> subjects
)
{
	// More elements than the grid of a launch has threads, so that a thread
	// takes several, along one axis and along two that do not merge; and
	// more axes than a kernel walks, none of which merge when they
	// alternate, so that the host walks the rest.
	const shape_type long_extents = { std::size_t(1) << 17 };
	const shape_type wide_extents = { std::size_t(1) << 9, std::size_t(1) << 9 };
	const shape_type deep_extents(17, 2);
	std::uint64_t seed = 1;
	for (const auto &subject : subjects)
	{
		INFO( subject.get_name() );
		const auto types = subject.list_sampled_types();

		std::size_t compared = 0;
		for (const auto &kind : subject.list_input_kinds(make_span(types)))
		{
			const auto long_test = subject.make_case(kind, long_extents);
			const std::vector<placement_assignment> long_assignments = {
				make_uniform_assignment(
					long_test,
					operand_placement(
						placement_layout::contiguous,
						placement_memory::device
					)
				),
				make_uniform_assignment(
					long_test,
					operand_placement(
						placement_layout::strided,
						placement_memory::device
					)
				),
			};
			compared += check_agreement(
				runner,
				long_test,
				make_span(long_assignments),
				seed
			);
			seed += long_assignments.size();

			const auto wide_test = subject.make_case(kind, wide_extents);
			const std::vector<placement_assignment> wide_assignments = {
				make_uniform_assignment(
					wide_test,
					operand_placement(
						placement_layout::strided,
						placement_memory::device
					)
				),
			};
			compared += check_agreement(
				runner,
				wide_test,
				make_span(wide_assignments),
				seed
			);
			seed += wide_assignments.size();

			const auto deep_test = subject.make_case(kind, deep_extents);
			std::vector<placement_assignment> deep_assignments;
			for (const auto memory : device_memories)
			{
				deep_assignments.push_back(
					make_uniform_assignment(
						deep_test,
						operand_placement(placement_layout::alternating, memory)
					)
				);
			}
			compared += check_agreement(
				runner,
				deep_test,
				make_span(deep_assignments),
				seed
			);
			seed += deep_assignments.size();
		}

		CHECK( compared > 0 );
	}
}

void check_agreement_in_place(
	const differential_run &runner,
	span<const elementwise_subject> subjects
)
{
	const std::vector<operand_placement> placements = {
		operand_placement(
			placement_layout::contiguous,
			placement_memory::device
		),
		operand_placement(placement_layout::strided, placement_memory::host),
		operand_placement(
			placement_layout::alternating,
			placement_memory::device
		),
	};
	std::uint64_t seed = 1;
	for (const auto &subject : subjects)
	{
		INFO( subject.get_name() );
		const auto types = subject.list_admitted_types();

		std::size_t assigned = 0;
		std::size_t compared = 0;
		for (const auto &kind : subject.list_input_kinds(make_span(types)))
		{
			const auto test = subject.make_case(kind, shape_type{ 4, 3, 5 });
			for (const auto &placement : placements)
			{
				const auto assignments =
					make_in_place_assignments(test, placement);

				assigned += assignments.size();
				compared += check_agreement(
					runner,
					test,
					make_span(assignments),
					seed
				);
				seed += assignments.size();
			}
		}

		CHECK( (assigned == 0 || compared > 0) );
	}
}

void check_agreement_on_notable_values(
	const differential_run &runner,
	span<const elementwise_subject> subjects
)
{
	check_notable_values(runner, subjects, false);
}

void check_agreement_on_excepted_notable_values(
	const differential_run &runner,
	span<const elementwise_subject> subjects
)
{
	check_notable_values(runner, subjects, true);
}

} // namespace cuda
} // namespace rexlib
