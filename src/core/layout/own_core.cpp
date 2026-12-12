// SPDX-License-Identifier: GPL-3.0-only

#include <core/layout/own_core.hpp>

#include <core/layout/axis_values.hpp>

#include <rexlib/core/span.hpp>

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace rexlib
{

namespace
{

void check_own_core(const core_dimensions_descriptor &core)
{
	if (core.has_run())
	{
		throw std::invalid_argument(
			"split_own_core: An input with a core of its own cannot lead it "
			"with a run of axes."
		);
	}
}

/**
 * @brief Split the trailing axes of an input off as the core of its own,
 * leaving its batch axes.
 */
strided_layout split_trailing_own_core(
	const strided_layout &layout,
	const core_dimensions_descriptor &core,
	strided_layout &own_core
)
{
	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;
	layout.get_extents(extents);
	layout.get_strides(strides);

	const auto core_rank = core.get_slots().size();
	if (extents.size() < core_rank)
	{
		throw std::invalid_argument(
			"split_own_core: An input does not have the axes of its core."
		);
	}

	const auto batch_end =
		static_cast<std::ptrdiff_t>(extents.size() - core_rank);
	const std::vector<std::size_t> core_extents(
		extents.begin() + batch_end,
		extents.end()
	);
	const std::vector<std::ptrdiff_t> core_strides(
		strides.begin() + batch_end,
		strides.end()
	);
	own_core = strided_layout::make_custom_layout(
		make_span(core_extents),
		make_span(core_strides),
		0
	);

	extents.resize(static_cast<std::size_t>(batch_end));
	strides.resize(static_cast<std::size_t>(batch_end));
	return strided_layout::make_custom_layout(
		make_span(extents),
		make_span(strides),
		layout.get_offset()
	);
}

/**
 * @brief Split the axes of an input that lie on the core axes of the frame
 * off as the core of its own, leaving its batch axes.
 */
strided_layout split_named_own_core(
	const core_frame &frame,
	const strided_layout &layout,
	const core_dimensions_descriptor &core,
	strided_layout &own_core
)
{
	const auto core_axes = frame.get_core_axes();
	const auto frame_rank = frame.get_frame_extents().size();
	if (
		core.get_slots().size() != core_axes.size() ||
		layout.get_rank() + core_axes[0] < frame_rank
	)
	{
		throw std::invalid_argument(
			"split_own_core: An input with a core of its own on the named "
			"axes needs one axis on each of them."
		);
	}

	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;
	const auto embedded = frame.embed(layout, true);
	embedded.get_extents(extents);
	embedded.get_strides(strides);

	const auto core_extents = select_axes(make_span(extents), core_axes);
	const auto core_strides = frame.select_core(make_span(strides));
	own_core = strided_layout::make_custom_layout(
		make_span(core_extents),
		make_span(core_strides),
		0
	);

	const auto batch_extents =
		select_axes(make_span(extents), frame.get_batch_axes());
	const auto batch_strides = frame.select_batch(make_span(strides));
	return strided_layout::make_custom_layout(
		make_span(batch_extents),
		make_span(batch_strides),
		layout.get_offset()
	);
}

} // anonymous namespace

strided_layout split_own_core(
	const core_frame &frame,
	const strided_layout &layout,
	const core_dimensions_descriptor &core,
	core_placement placement,
	strided_layout &own_core
)
{
	check_own_core(core);
	if (placement == core_placement::named && !core.is_empty())
	{
		return split_named_own_core(frame, layout, core, own_core);
	}
	return split_trailing_own_core(layout, core, own_core);
}

} // namespace rexlib
