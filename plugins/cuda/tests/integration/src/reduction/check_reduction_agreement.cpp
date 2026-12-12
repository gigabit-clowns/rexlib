// SPDX-License-Identifier: GPL-3.0-only

#include "check_reduction_agreement.hpp"

#include <catch2/catch_test_macros.hpp>

#include "../differential/check_agreement.hpp"
#include "../differential/notable_values.hpp"
#include "../differential/operand_placement.hpp"
#include "../differential/placement_assignment.hpp"
#include "../differential/placement_sweep.hpp"
#include "../differential/value_domain.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rexlib
{
namespace cuda
{

namespace
{

using placement_layout = operand_placement::layout;
using placement_memory = operand_placement::memory;
using shape_type = std::vector<std::size_t>;

/// The memories of the device's context; a reduction does not read the
/// memory of another context.
const std::vector<placement_memory> device_memories = {
	placement_memory::device,
	placement_memory::host,
};

/// An axis set of a small array, and whether the output keeps it.
struct axis_set
{
	ops::axis_list axes;
	bool keep_dimensions;
};

/// A reduction of a large array.
struct large_reduction
{
	shape_type extents;
	ops::axis_list axes;
	placement_layout layout;
};

/// The assignment of every operand in a layout, in device memory.
placement_assignment place_uniformly(
	const differential_case &test,
	placement_layout layout
)
{
	return make_uniform_assignment(
		test,
		operand_placement(layout, placement_memory::device)
	);
}

/// Check that each subject admits as many types as it says.
void check_admitted_types(span<const reduction_subject> subjects)
{
	for (const auto &subject : subjects)
	{
		INFO( subject.get_name() );
		CHECK(
			subject.list_admitted_types().size() ==
			subject.get_admitted_type_count()
		);
	}
}

/// The number of elements a reduction along some axes folds into each
/// output element.
std::uint64_t count_reduced(
	const shape_type &extents,
	const ops::axis_list &axes
)
{
	std::uint64_t result = 1;
	for (const auto axis : axes)
	{
		result *= extents[axis];
	}

	return result;
}

/// Every step-th axis of a rank, from the first given.
ops::axis_list list_axes(
	std::size_t rank,
	std::size_t step,
	std::size_t first
)
{
	ops::axis_list result;
	for (std::size_t axis = first; axis < rank; axis += step)
	{
		result.push_back(axis);
	}

	return result;
}

/// Whether a subject is made along a set of axes.
bool takes_axes(
	const reduction_subject &subject,
	const ops::axis_list &axes
) noexcept
{
	return !subject.takes_one_axis() || axes.size() == 1;
}

/// The steps between the two notable values of a pair: every step up to
/// the number of values when they are few, and some spread out otherwise.
std::vector<std::size_t> list_pair_steps(std::size_t count)
{
	std::vector<std::size_t> result;
	if (count <= 32)
	{
		for (std::size_t step = 0; step < count; ++step)
		{
			result.push_back(step);
		}
		return result;
	}

	for (const std::size_t step : { 0, 1, 2, 3, 5, 8, 13, 21, 34, 55, 89 })
	{
		if (step < count)
		{
			result.push_back(step);
		}
	}
	return result;
}

} // anonymous namespace

void check_reduction_across_layouts(
	const differential_run &runner,
	span<const reduction_subject> subjects
)
{
	check_admitted_types(subjects);

	const shape_type extents = { 6, 5, 4 };
	const std::vector<axis_set> axis_sets = {
		{ { 0 }, false },
		{ { 1 }, false },
		{ { 2 }, false },
		{ { 0, 1 }, false },
		{ { 0, 2 }, false },
		{ { 1, 2 }, false },
		{ { 0, 1, 2 }, false },
		{ {}, false },
		{ { 1 }, true },
		{ { 0, 2 }, true },
	};

	std::uint64_t seed = 1;
	for (const auto &subject : subjects)
	{
		INFO( subject.get_name() );
		for (const auto type : subject.list_admitted_types())
		{
			INFO( to_string(type) );
			std::size_t compared = 0;
			for (const auto &set : axis_sets)
			{
				if (
					(set.keep_dimensions && !subject.keeps_axes()) ||
					!takes_axes(subject, set.axes)
				)
				{
					continue;
				}
				const auto test = subject.make_case(
					type,
					extents,
					set.axes,
					set.keep_dimensions,
					subject.make_domain(type)
				);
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

			CHECK( compared > 0 );
		}
	}
}

void check_reduction_over_empty_axes(
	const differential_run &runner,
	span<const reduction_subject> subjects
)
{
	// More reduced axes than a kernel takes, none merging, one of them
	// empty: first, where the kernel walks it, and last, where the host
	// does.
	shape_type empty_first(18, 2);
	empty_first.front() = 0;
	shape_type empty_last(18, 2);
	empty_last.back() = 0;
	const std::vector<large_reduction> reductions = {
		// Nothing along the axis reduced.
		{ { 3, 0, 4 }, { 1 }, placement_layout::strided },
		{ empty_first, list_axes(18, 1, 0), placement_layout::alternating },
		{ empty_last, list_axes(18, 1, 0), placement_layout::alternating },
		// Nothing along any axis reduced, into one element.
		{ { 3, 0, 4 }, { 0, 1, 2 }, placement_layout::strided },
		{ { 0 }, { 0 }, placement_layout::contiguous },
		// Nothing kept.
		{ { 3, 0, 4 }, { 0, 2 }, placement_layout::strided },
		{ { 0, 5 }, { 1 }, placement_layout::contiguous },
	};

	std::uint64_t seed = 1;
	for (const auto &subject : subjects)
	{
		INFO( subject.get_name() );
		if (!subject.admits_empty_axes())
		{
			continue;
		}
		for (const auto type : subject.list_admitted_types())
		{
			INFO( to_string(type) );
			std::size_t compared = 0;
			for (const auto &reduction : reductions)
			{
				if (!takes_axes(subject, reduction.axes))
				{
					continue;
				}
				const auto test = subject.make_case(
					type,
					reduction.extents,
					reduction.axes,
					false,
					value_domain()
				);
				const std::vector<placement_assignment> assignments = {
					place_uniformly(test, placement_layout::contiguous),
					place_uniformly(test, reduction.layout),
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
}

void check_reduction_on_notable_values(
	const differential_run &runner,
	span<const reduction_subject> subjects
)
{
	const auto domain = value_domain::make_notable();
	std::uint64_t seed = 1;
	for (const auto &subject : subjects)
	{
		INFO( subject.get_name() );
		for (const auto type : subject.list_admitted_types())
		{
			INFO( to_string(type) );
			// The notable values repeat along the array, so the element at
			// count + step along the second row pairs with the one at step
			// along the first: each column is a pair step values apart.
			const auto count = count_notable_values(type, domain);
			std::size_t compared = 0;
			for (const auto step : list_pair_steps(count))
			{
				INFO( "pairs " << step << " apart" );
				const auto test = subject.make_case(
					type,
					{ 2, count + step },
					{ 0 },
					false,
					domain
				);
				const std::vector<placement_assignment> assignments = {
					place_uniformly(test, placement_layout::contiguous),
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
}

void check_reduction_on_large_arrays(
	const differential_run &runner,
	span<const reduction_subject> subjects,
	span<const numerical_type> types
)
{
	const std::size_t long_rank = 17;
	const shape_type high_rank(long_rank, 2);
	const std::vector<large_reduction> reductions = {
		// Many outputs, each of a short line.
		{ { 1U << 22, 4 }, { 1 }, placement_layout::contiguous },
		// Few outputs, each of a long line split across a merge.
		{ { 1U << 22, 4 }, { 0 }, placement_layout::contiguous },
		// One output of the longest line, contiguous and strided.
		{ { 1U << 24 }, { 0 }, placement_layout::contiguous },
		{ { 1U << 24 }, { 0 }, placement_layout::strided },
		// 2^17 along a reduced axis, and 2^17 kept.
		{ { 3, 1U << 17 }, { 1 }, placement_layout::reversed },
		{ { 1U << 17, 3 }, { 1 }, placement_layout::transposed },
		// Few outputs along an outer axis, whose lanes go first: in one
		// pass, with fewer lanes than the tile holds, and with fewer
		// elements than its rows.
		{ { 1000, 5 }, { 0 }, placement_layout::contiguous },
		{ { 40, 3 }, { 0 }, placement_layout::reversed },
		// Lines shared out over warps, and over a block.
		{ { 4096, 64 }, { 1 }, placement_layout::contiguous },
		{ { 16, 8192 }, { 1 }, placement_layout::strided },
		// More axes than a kernel takes, none merging: all reduced and none
		// reduced, so the host walks the reduced or the kept axes; then
		// every other one, which a kernel takes on both sides. The host
		// walking both at once needs 2^34 elements.
		{
			high_rank,
			list_axes(long_rank, 1, 0),
			placement_layout::alternating
		},
		{ high_rank, {}, placement_layout::alternating },
		{
			high_rank,
			list_axes(long_rank, 2, 1),
			placement_layout::alternating
		},
		// More axes kept than a kernel takes, along the last one.
		{
			shape_type(long_rank + 1, 2),
			{ long_rank },
			placement_layout::alternating
		},
	};

	std::uint64_t seed = 1;
	for (const auto &subject : subjects)
	{
		INFO( subject.get_name() );
		const auto admitted = subject.list_admitted_types();
		for (const auto type : types)
		{
			INFO( to_string(type) );
			if (
				std::find(admitted.begin(), admitted.end(), type) ==
				admitted.end()
			)
			{
				continue;
			}
			std::size_t compared = 0;
			std::size_t expected = 0;
			for (const auto &reduction : reductions)
			{
				if (!takes_axes(subject, reduction.axes))
				{
					continue;
				}
				const auto domain = subject.make_large_domain(
					type,
					count_reduced(reduction.extents, reduction.axes)
				);
				if (!domain)
				{
					continue;
				}
				++expected;
				const auto test = subject.make_case(
					type,
					reduction.extents,
					reduction.axes,
					false,
					*domain
				);
				const std::vector<placement_assignment> assignments = {
					place_uniformly(test, reduction.layout),
				};
				compared += check_agreement(
					runner,
					test,
					make_span(assignments),
					seed
				);
				seed += assignments.size();
			}

			CHECK( compared == expected );
		}
	}
}

} // namespace cuda
} // namespace rexlib
