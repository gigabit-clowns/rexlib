// SPDX-License-Identifier: GPL-3.0-only

#include "slice_insertion_offsets.hpp"

#include <rexlib/core/dispatch/slice_insertion_layout_plan.hpp>
#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/layout/joint_layout.hpp>

namespace rexlib
{
namespace cuda
{

namespace
{

/**
 * @brief Append the offsets of the first operands of a layout at each of
 * its elements.
 */
void append_rows(
	const joint_layout &layout,
	std::size_t count,
	std::size_t width,
	std::vector<std::int64_t> &values
)
{
	joint_cursor cursor;
	for (std::size_t index = 0; index < count; ++index)
	{
		layout.seek(cursor, index);
		const auto offsets = cursor.get_offsets();
		for (std::size_t operand = 0; operand < width; ++operand)
		{
			values.push_back(static_cast<std::int64_t>(offsets[operand]));
		}
	}
}

} // anonymous namespace

slice_insertion_offsets::slice_insertion_offsets(
	const slice_insertion_layout_plan &plan,
	std::size_t input_count,
	std::size_t output_count
)
	: m_starts{}
	, m_widths{ input_count + output_count, input_count, input_count,
		input_count }
	, m_counts{
		plan.get_kept_count(),
		plan.get_slice_count(),
		plan.get_image_count(),
		plan.get_shift_count()
	}
{
	const joint_layout *layouts[4] = {
		&plan.get_kept_layout(),
		&plan.get_slice_layout(),
		&plan.get_image_layout(),
		&plan.get_shift_layout()
	};
	for (std::size_t group = 0; group < 4; ++group)
	{
		m_starts[group] = m_values.size();
		append_rows(
			*layouts[group], m_counts[group], m_widths[group], m_values
		);
	}
}

span<const std::int64_t> slice_insertion_offsets::get_values() const noexcept
{
	return make_span(m_values);
}

std::size_t slice_insertion_offsets::get_start(
	insertion_group group
) const noexcept
{
	return m_starts[static_cast<std::size_t>(group)];
}

std::size_t slice_insertion_offsets::get_width(
	insertion_group group
) const noexcept
{
	return m_widths[static_cast<std::size_t>(group)];
}

std::size_t slice_insertion_offsets::get_count(
	insertion_group group
) const noexcept
{
	return m_counts[static_cast<std::size_t>(group)];
}

} // namespace cuda
} // namespace rexlib
