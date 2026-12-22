// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_layout.hpp"
#include "slice_samples.hpp"

#include <rexlib/core/dispatch/slice_matching_layout_plan.hpp>
#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/layout/joint_layout.hpp>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

/// An axis of the frame: its extent and the stride of each operand of the
/// plan's layouts along it.
struct frame_axis
{
	std::int64_t extent;
	std::vector<std::ptrdiff_t> strides;
};

using axis_list = std::vector<frame_axis>;

/**
 * @brief List the axes of a layout of the plan in the order of the frame.
 *
 * The first dimension of such a layout is the last of its axes.
 */
axis_list list_axes(const joint_layout &layout)
{
	const auto rank = layout.get_rank();
	const auto operand_count = layout.get_number_of_operands();
	const auto extents = layout.get_extents();
	axis_list result(rank);
	for (std::size_t dimension = 0; dimension < rank; ++dimension)
	{
		auto &axis = result[rank - 1 - dimension];
		axis.extent = static_cast<std::int64_t>(extents[dimension]);
		axis.strides.resize(operand_count);
		for (std::size_t operand = 0; operand < operand_count; ++operand)
		{
			axis.strides[operand] = layout.get_strides(operand)[dimension];
		}
	}
	return result;
}

/// Count the elements of some axes.
std::int64_t count_elements(const axis_list &axes) noexcept
{
	std::int64_t result = 1;
	for (const auto &axis : axes)
	{
		result *= axis.extent;
	}
	return result;
}

/// The operand of the plan's layouts each column of the table reads, or
/// slice_matching_inputs::none.
using column_operands = std::array<std::size_t, slice_matching_column_count>;

/// The offset of an operand at a position of some axes.
std::int64_t offset_at(
	const axis_list &axes,
	const std::vector<std::int64_t> &position,
	std::size_t operand
) noexcept
{
	std::int64_t result = 0;
	for (std::size_t axis = 0; axis < axes.size(); ++axis)
	{
		result += position[axis] *
			static_cast<std::int64_t>(axes[axis].strides[operand]);
	}
	return result;
}

/**
 * @brief Append the rows of a group: for each of its elements, the offset
 * of each column, counted from a base.
 *
 * The axes are those of the group, kept ones first, and the last one is
 * the fastest.
 */
void append_rows(
	const axis_list &axes,
	const column_operands &columns,
	const std::array<std::int64_t, slice_matching_column_count> &base,
	std::vector<std::int64_t> &values
)
{
	const auto count = count_elements(axes);
	std::vector<std::int64_t> position(axes.size(), 0);
	for (std::int64_t element = 0; element < count; ++element)
	{
		for (std::size_t column = 0; column < columns.size(); ++column)
		{
			auto offset = base[column];
			const auto operand = columns[column];
			if (operand != slice_matching_inputs::none)
			{
				offset += offset_at(axes, position, operand);
			}
			values.push_back(offset);
		}

		for (auto axis = axes.size(); axis-- > 0;)
		{
			if (++position[axis] < axes[axis].extent)
			{
				break;
			}
			position[axis] = 0;
		}
	}
}

/// The index of a group in the arrays that hold a value per group.
constexpr std::size_t index_of(slice_matching_group group) noexcept
{
	return static_cast<std::size_t>(group);
}

/// The axes of each group, and whether they hold any hypothesis.
struct group_axes
{
	std::array<axis_list, slice_matching_group_count> kept;
	std::array<axis_list, slice_matching_group_count> reduced;
	bool has_hypotheses;
};

/// Tell whether an operand of the plan's layouts steps along an axis.
bool steps_along(const frame_axis &axis, std::size_t operand) noexcept
{
	return operand != slice_matching_inputs::none &&
		axis.strides[operand] != 0;
}

/// The group of an axis of the slices: the pairing if an operand of the
/// rows steps along it, the columns otherwise.
std::size_t find_slice_group(
	const frame_axis &axis,
	span<const std::size_t> row_operands
) noexcept
{
	const auto steps = std::any_of(
		row_operands.begin(),
		row_operands.end(),
		[&axis] (std::size_t operand) { return steps_along(axis, operand); }
	);
	return index_of(
		steps ? slice_matching_group::pairing : slice_matching_group::columns
	);
}

/**
 * @brief Sort the axes of the plan's layouts into the groups.
 *
 * An axis the scores sum that has no element belongs to no group: nothing
 * is summed along it, and the result holds no hypothesis.
 *
 * @param plan The plan of the matching.
 * @param row_operands The operands of the rows in the plan's layouts, or
 * slice_matching_inputs::none.
 */
group_axes sort_axes(
	const slice_matching_layout_plan &plan,
	span<const std::size_t> row_operands
)
{
	group_axes result{};
	result.has_hypotheses = true;
	for (auto &axis : list_axes(plan.get_kept_slice_layout()))
	{
		const auto group = find_slice_group(axis, row_operands);
		result.kept[group].push_back(std::move(axis));
	}
	for (auto &axis : list_axes(plan.get_reduced_slice_layout()))
	{
		if (axis.extent == 0)
		{
			result.has_hypotheses = false;
			continue;
		}
		const auto group = find_slice_group(axis, row_operands);
		result.reduced[group].push_back(std::move(axis));
	}

	const auto element = plan.get_element_operand();
	const auto images = index_of(slice_matching_group::images);
	for (auto &axis : list_axes(plan.get_image_layout()))
	{
		auto &lists = steps_along(axis, element) ? result.kept : result.reduced;
		lists[images].push_back(std::move(axis));
	}
	const auto shifts = index_of(slice_matching_group::shifts);
	for (auto &axis : list_axes(plan.get_shift_layout()))
	{
		auto &lists = steps_along(axis, element) ? result.kept : result.reduced;
		lists[shifts].push_back(std::move(axis));
	}
	return result;
}

/// Tell whether an operand steps along any axis of a group.
bool steps_in_group(
	const group_axes &axes,
	slice_matching_group group,
	std::size_t operand
) noexcept
{
	const auto steps = [operand] (const frame_axis &axis)
	{
		return steps_along(axis, operand);
	};
	const auto &kept = axes.kept[index_of(group)];
	const auto &reduced = axes.reduced[index_of(group)];
	return std::any_of(kept.begin(), kept.end(), steps) ||
		std::any_of(reduced.begin(), reduced.end(), steps);
}

/**
 * @brief Find the offset of each column at the first element of a layout.
 *
 * @return std::array<std::int64_t, slice_matching_column_count> The
 * offsets, 0 for a column without operand or a layout without elements.
 */
std::array<std::int64_t, slice_matching_column_count> find_base(
	const joint_layout &layout,
	const column_operands &columns
)
{
	std::array<std::int64_t, slice_matching_column_count> result{};
	if (layout.compute_element_count() == 0)
	{
		return result;
	}

	joint_cursor cursor;
	layout.seek(cursor, 0);
	const auto offsets = cursor.get_offsets();
	for (std::size_t column = 0; column < columns.size(); ++column)
	{
		if (columns[column] != slice_matching_inputs::none)
		{
			result[column] = static_cast<std::int64_t>(offsets[columns[column]]);
		}
	}
	return result;
}

/// Choose the smallest tile with a row per shift, or the largest one.
slice_matching_tile choose_tile(
	span<const slice_matching_tile> tiles,
	std::int64_t shift_count
) noexcept
{
	const auto *match = std::find_if(
		tiles.begin(),
		tiles.end(),
		[shift_count] (const slice_matching_tile &tile)
		{
			return static_cast<std::int64_t>(tile.rows) >= shift_count;
		}
	);
	return match == tiles.end() ? tiles[tiles.size() - 1] : *match;
}

/// Round a count up to whole units.
std::int64_t divide_up(std::int64_t count, std::int64_t unit) noexcept
{
	return (count + unit - 1) / unit;
}

/**
 * @brief Find the largest count up to a limit that a predicate takes,
 * which takes every smaller one.
 *
 * @return std::int64_t The count, or 0 if it does not take 1.
 */
template <typename Fits>
std::int64_t find_largest(std::int64_t limit, Fits &&fits)
{
	std::int64_t low = 0;
	auto high = limit;
	while (low < high)
	{
		const auto middle = low + (high - low + 1) / 2;
		if (fits(middle))
		{
			low = middle;
		}
		else
		{
			high = middle - 1;
		}
	}
	return low;
}

/**
 * @brief Shorten a range to whole kept elements, if it is cut and can hold
 * one.
 *
 * @param count The elements of the range.
 * @param total The elements of the group.
 * @param unit The elements of a kept element.
 */
std::int64_t align_cut(
	std::int64_t count,
	std::int64_t total,
	std::int64_t unit
) noexcept
{
	return count < total && count >= unit ? count - count % unit : count;
}

/// Tell whether a range cuts a kept element apart.
bool cuts_element(
	std::int64_t count,
	std::int64_t total,
	std::int64_t unit
) noexcept
{
	return count < total && count % unit != 0;
}

} // anonymous namespace

std::size_t slice_matching_scratch_sizes::get_run_bytes() const noexcept
{
	return used + slice_states + slices + row_states + row_samples +
		row_weights + row_ends + phases + live + flags + lists + counts +
		power_parts + cross_parts + column_sums + marks + mark_sums + terms +
		unit_shells;
}

slice_matching_layout::slice_matching_layout(
	const slice_matching_layout_plan &plan,
	const slice_matching_inputs &inputs,
	std::size_t real_size,
	const slice_matching_run_rules &rules,
	std::size_t part_samples,
	std::size_t scratch_bytes
)
	: m_counts{}
	, m_reduced_counts{}
	, m_starts{}
	, m_mark_steps{}
	, m_tile{}
	, m_image_span(1)
	, m_row_group_images(1)
	, m_span_row_groups(1)
	, m_slice_extent(static_cast<std::int64_t>(plan.get_slice_extent()))
	, m_sample_count(0)
	, m_part_samples(static_cast<std::int64_t>(part_samples))
	, m_real_size(static_cast<std::int64_t>(real_size))
	, m_radial_count(0)
	, m_volume_count(0)
	, m_output_count(1)
	, m_element_size(static_cast<std::int64_t>(plan.get_element_size()))
	, m_measure(rules.measure)
	, m_takes_kept_columns(rules.takes_kept_columns)
	, m_row_phases(false)
	, m_accumulates(false)
	, m_scratch_sizes{}
{
	const auto tiles = rules.tiles;
	if (
		tiles.empty() ||
		rules.measure == nullptr ||
		plan.get_output_count() > slice_matching_max_outputs ||
		part_samples == 0 ||
		part_samples % static_cast<std::size_t>(sample_stride) != 0
	)
	{
		throw std::invalid_argument(
			"slice_matching_layout: A matching needs a tile, a measure of "
			"its statistic, at most two outputs and parts of whole strides "
			"of samples."
		);
	}

	const auto operand_of = [&plan] (std::size_t input)
	{
		return input == slice_matching_inputs::none
			? slice_matching_inputs::none
			: plan.get_index_operand(input);
	};
	const std::array<std::size_t, 4> row_operands = {{
		operand_of(inputs.image),
		operand_of(inputs.transfer),
		operand_of(inputs.radial),
		operand_of(inputs.shift)
	}};
	const auto axes = sort_axes(plan, make_span(row_operands));
	const auto pairing = index_of(slice_matching_group::pairing);
	const auto images = index_of(slice_matching_group::images);
	const auto shifts = index_of(slice_matching_group::shifts);

	const auto shift_operand = operand_of(inputs.shift);
	m_row_phases =
		steps_in_group(axes, slice_matching_group::pairing, shift_operand) ||
		steps_in_group(axes, slice_matching_group::images, shift_operand);

	// The table.
	const auto output_of = [&plan] (std::size_t output)
	{
		return output < plan.get_output_count()
			? plan.get_output_operand(output)
			: slice_matching_inputs::none;
	};
	const column_operands sources = {{
		inputs.mark,
		inputs.accumulators[0],
		output_of(0),
		inputs.accumulators[1],
		output_of(1),
		inputs.image,
		inputs.transfer,
		inputs.radial,
		inputs.shift,
		inputs.transform,
		operand_of(inputs.volume),
		operand_of(inputs.radial)
	}};
	const auto base = find_base(plan.get_kept_slice_layout(), sources);
	const std::array<std::int64_t, slice_matching_column_count> no_base{};
	for (std::size_t group = 0; group < slice_matching_group_count; ++group)
	{
		const auto kept_count = count_elements(axes.kept[group]);
		m_reduced_counts[group] = count_elements(axes.reduced[group]);
		m_counts[group] = kept_count * m_reduced_counts[group];
		m_output_count *= kept_count;
		m_starts[group] = static_cast<std::int64_t>(m_offsets.size());
		const auto &reduced = axes.reduced[group];
		const auto marks_differ = std::any_of(
			reduced.begin(),
			reduced.end(),
			[&inputs] (const frame_axis &axis)
			{
				return steps_along(axis, inputs.mark);
			}
		);
		m_mark_steps[group] = marks_differ ? 1 : m_reduced_counts[group];

		auto ordered = axes.kept[group];
		ordered.insert(
			ordered.end(),
			axes.reduced[group].begin(),
			axes.reduced[group].end()
		);
		append_rows(
			ordered,
			sources,
			group == pairing ? base : no_base,
			m_offsets
		);
	}

	m_radial_count = static_cast<std::int64_t>(
		plan.get_input_layout(inputs.radial).compute_element_count()
	);
	m_volume_count = static_cast<std::int64_t>(
		plan.get_input_layout(inputs.volume).compute_element_count()
	);

	// The tile and the row groups.
	const auto shift_count = m_counts[shifts];
	m_tile = choose_tile(tiles, shift_count);
	m_image_span =
		m_reduced_counts[images] > 1 ? m_reduced_counts[images] : m_counts[images];
	m_row_group_images = std::min(
		m_image_span,
		std::max(
			std::int64_t(1),
			static_cast<std::int64_t>(m_tile.rows) / shift_count
		)
	);
	m_span_row_groups = divide_up(m_image_span, m_row_group_images);

	m_sample_count = static_cast<std::int64_t>(
		count_slice_samples(plan.get_slice_extent())
	);

	if (m_output_count == 0)
	{
		return;
	}
	if (!axes.has_hypotheses || m_sample_count == 0)
	{
		// The scores are those to add to: the sum of no run.
		m_accumulates = true;
		m_scratch_sizes.sums =
			static_cast<std::size_t>(m_output_count * m_element_size * 8);
		return;
	}

	plan_runs(scratch_bytes);
}

std::int64_t slice_matching_layout::get_count(
	slice_matching_group group
) const noexcept
{
	return m_counts[static_cast<std::size_t>(group)];
}

std::int64_t slice_matching_layout::get_reduced_count(
	slice_matching_group group
) const noexcept
{
	return m_reduced_counts[static_cast<std::size_t>(group)];
}

span<const std::int64_t> slice_matching_layout::get_offsets() const noexcept
{
	return make_span(m_offsets);
}

std::int64_t slice_matching_layout::get_start(
	slice_matching_group group
) const noexcept
{
	return m_starts[static_cast<std::size_t>(group)];
}

slice_matching_tile slice_matching_layout::get_tile() const noexcept
{
	return m_tile;
}

std::int64_t slice_matching_layout::get_image_span() const noexcept
{
	return m_image_span;
}

std::int64_t slice_matching_layout::get_row_group_images() const noexcept
{
	return m_row_group_images;
}

std::int64_t slice_matching_layout::get_row_group_count() const noexcept
{
	return get_count(slice_matching_group::images) / m_image_span *
		m_span_row_groups;
}

std::int64_t slice_matching_layout::get_first_image(
	std::int64_t row_group
) const noexcept
{
	const auto span_index = row_group / m_span_row_groups;
	const auto in_span = row_group % m_span_row_groups;
	return span_index * m_image_span + in_span * m_row_group_images;
}

std::int64_t slice_matching_layout::get_slice_extent() const noexcept
{
	return m_slice_extent;
}

std::int64_t slice_matching_layout::get_sample_count() const noexcept
{
	return m_sample_count;
}

std::int64_t slice_matching_layout::get_padded_sample_count() const noexcept
{
	return divide_up(m_sample_count, sample_stride) * sample_stride;
}

std::int64_t slice_matching_layout::get_part_samples() const noexcept
{
	return m_part_samples;
}

std::int64_t slice_matching_layout::get_part_count() const noexcept
{
	return divide_up(m_sample_count, m_part_samples);
}

bool slice_matching_layout::has_row_phases() const noexcept
{
	return m_row_phases;
}

span<const slice_matching_run> slice_matching_layout::get_runs() const noexcept
{
	return make_span(m_runs);
}

bool slice_matching_layout::accumulates() const noexcept
{
	return m_accumulates;
}

const slice_matching_scratch_sizes&
slice_matching_layout::get_scratch_sizes() const noexcept
{
	return m_scratch_sizes;
}

std::int64_t slice_matching_layout::get_radial_count() const noexcept
{
	return m_radial_count;
}

std::int64_t slice_matching_layout::get_volume_count() const noexcept
{
	return m_volume_count;
}

std::int64_t slice_matching_layout::get_real_size() const noexcept
{
	return m_real_size;
}

std::int64_t slice_matching_layout::get_mark_step(
	slice_matching_group group
) const noexcept
{
	return m_mark_steps[index_of(group)];
}

slice_matching_scratch_sizes slice_matching_layout::measure(
	std::int64_t pairing_count,
	std::int64_t column_count,
	std::int64_t row_group_count
) const noexcept
{
	const auto shift_count = get_count(slice_matching_group::shifts);
	const auto images = get_first_image(row_group_count);
	const auto rows = images * shift_count;
	const auto slices = pairing_count * column_count;
	const auto samples = get_padded_sample_count();
	const auto complex_size = 2 * m_real_size;
	const auto table_size =
		(m_slice_extent + m_slice_extent / 2 + 1) * complex_size;

	slice_matching_scratch_sizes sizes{};
	const auto to_size = [] (std::int64_t bytes)
	{
		return static_cast<std::size_t>(bytes);
	};
	sizes.used = to_size(slices);
	sizes.slice_states = to_size(slices * slice_state_bytes);
	sizes.slices = to_size(slices * samples * complex_size);
	sizes.row_states = to_size(pairing_count * images * row_state_bytes);
	sizes.row_samples =
		to_size(pairing_count * images * samples * complex_size);
	sizes.row_weights =
		to_size(pairing_count * images * samples * m_real_size);
	sizes.row_ends = to_size(pairing_count * images * 4);
	sizes.phases = to_size(
		(m_row_phases ? pairing_count * rows : shift_count) * table_size
	);
	m_measure(
		*this,
		{ pairing_count, column_count, row_group_count },
		sizes
	);
	sizes.last_shells = to_size((m_radial_count + 1) * 4);
	sizes.sums = 0;
	return sizes;
}

void slice_matching_layout::plan_runs(std::size_t scratch_bytes)
{
	const auto pairing_total = get_count(slice_matching_group::pairing);
	const auto column_total = get_count(slice_matching_group::columns);
	const auto row_group_total = get_row_group_count();
	const auto fits = [this, scratch_bytes] (
		std::int64_t pairing_count,
		std::int64_t column_count,
		std::int64_t row_group_count
	)
	{
		return measure(pairing_count, column_count, row_group_count)
			.get_run_bytes() <= scratch_bytes;
	};
	const auto reduced_pairing =
		get_reduced_count(slice_matching_group::pairing);
	const auto reduced_columns =
		get_reduced_count(slice_matching_group::columns);
	const auto reduces_images =
		get_reduced_count(slice_matching_group::images) > 1;

	// The columns that fit with every row. A tile of them, or the columns
	// of a kept element, is the least a run takes: with fewer the rows are
	// cut instead.
	const auto least_columns = std::min(
		column_total,
		m_takes_kept_columns
			? reduced_columns
			: static_cast<std::int64_t>(m_tile.columns)
	);
	// A grid holds no more tiles of columns than max_grid_extent.
	const auto column_limit = std::min(
		column_total,
		max_grid_extent * static_cast<std::int64_t>(m_tile.columns)
	);
	auto column_count = find_largest(
		column_limit,
		[&fits, row_group_total] (std::int64_t count)
		{
			return fits(1, count, row_group_total);
		}
	);
	std::int64_t pairing_count = 1;
	auto row_group_count = row_group_total;
	if (column_count >= least_columns)
	{
		column_count = align_cut(column_count, column_total, reduced_columns);
		if (column_count == column_total)
		{
			pairing_count = std::max(
				std::int64_t(1),
				find_largest(
					pairing_total,
					[&fits, column_total, row_group_total] (std::int64_t count)
					{
						return fits(count, column_total, row_group_total);
					}
				)
			);
			pairing_count =
				align_cut(pairing_count, pairing_total, reduced_pairing);
		}
	}
	else
	{
		column_count = least_columns;
		row_group_count = std::max(
			std::int64_t(1),
			find_largest(
				row_group_total,
				[&fits, least_columns] (std::int64_t count)
				{
					return fits(1, least_columns, count);
				}
			)
		);
		if (reduces_images)
		{
			row_group_count =
				align_cut(row_group_count, row_group_total, m_span_row_groups);
		}
	}

	m_accumulates =
		cuts_element(column_count, column_total, reduced_columns) ||
		cuts_element(pairing_count, pairing_total, reduced_pairing) ||
		(
			reduces_images &&
			cuts_element(row_group_count, row_group_total, m_span_row_groups)
		);

	for (
		std::int64_t first_pairing = 0;
		first_pairing < pairing_total;
		first_pairing += pairing_count
	)
	{
		for (
			std::int64_t first_column = 0;
			first_column < column_total;
			first_column += column_count
		)
		{
			auto extracts = true;
			for (
				std::int64_t first_row_group = 0;
				first_row_group < row_group_total;
				first_row_group += row_group_count
			)
			{
				m_runs.push_back({
					first_pairing,
					std::min(pairing_count, pairing_total - first_pairing),
					first_column,
					std::min(column_count, column_total - first_column),
					first_row_group,
					std::min(row_group_count, row_group_total - first_row_group),
					extracts
				});
				extracts = false;
			}
		}
	}

	m_scratch_sizes = measure(pairing_count, column_count, row_group_count);
	m_scratch_sizes.sums = m_accumulates
		? static_cast<std::size_t>(m_output_count * m_element_size * 8)
		: 0;
}

} // namespace cuda
} // namespace rexlib
