// SPDX-License-Identifier: GPL-3.0-only

#include "core_layout_kind.hpp"

#include <cstddef>

namespace rexlib
{
namespace cpu
{

core_layout_kind classify_core_layout(const operand_core &core) noexcept
{
	if (core.get_rank() == 1)
	{
		return core.get_stride(0) == 1
			? core_layout_kind::vector_contiguous
			: core_layout_kind::generic;
	}

	// An axis of one element is never stepped, so its stride does not
	// count.
	const auto rows = core.get_extent(0);
	const auto columns = core.get_extent(1);
	const auto row_stride = core.get_stride(0);
	const auto column_stride = core.get_stride(1);

	if (
		(columns == 1 || column_stride == 1) &&
		(rows == 1 || row_stride == static_cast<std::ptrdiff_t>(columns))
	)
	{
		return core_layout_kind::row_major_contiguous;
	}
	if (
		(rows == 1 || row_stride == 1) &&
		(columns == 1 || column_stride == static_cast<std::ptrdiff_t>(rows))
	)
	{
		return core_layout_kind::column_major_contiguous;
	}
	return core_layout_kind::generic;
}

bool is_row_major_compatible(core_layout_kind kind) noexcept
{
	return
		kind == core_layout_kind::row_major_contiguous ||
		kind == core_layout_kind::vector_contiguous;
}

bool is_column_major_compatible(core_layout_kind kind) noexcept
{
	return
		kind == core_layout_kind::column_major_contiguous ||
		kind == core_layout_kind::vector_contiguous;
}

} // namespace cpu
} // namespace rexlib
