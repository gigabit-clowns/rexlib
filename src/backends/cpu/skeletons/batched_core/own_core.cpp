// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/skeletons/batched_core/own_core.hpp>

#include <core/layout/axis_values.hpp>

#include <rexlib/core/span.hpp>

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace rexlib
{
namespace cpu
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
	operand_core &own_core
)
{
	std::vector<std::size_t> batch_extents;
	std::vector<std::ptrdiff_t> batch_strides;
	own_core = split_trailing_core(
		layout,
		core.get_slots().size(),
		batch_extents,
		batch_strides
	);

	return strided_layout::make_custom_layout(
		make_span(batch_extents),
		make_span(batch_strides),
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
	operand_core &own_core
)
{
	const auto core_axes = frame.get_core_axes();
	const auto frame_rank = frame.get_frame_extents().size();
	if (
		core.get_slots().size() != core_axes.size() ||
		core_axes.size() > 3 ||
		layout.get_rank() + core_axes[0] < frame_rank
	)
	{
		throw std::invalid_argument(
			"split_own_core: An input with a core of its own on the named "
			"axes needs one axis on each of them, three at most."
		);
	}

	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;
	const auto embedded = frame.embed(layout, true);
	embedded.get_extents(extents);
	embedded.get_strides(strides);

	const auto core_extents = select_axes(make_span(extents), core_axes);
	const auto core_strides = frame.select_core(make_span(strides));
	own_core =
		make_operand_core(make_span(core_extents), make_span(core_strides));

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
	operand_core &own_core
)
{
	check_own_core(core);

	if (placement == core_placement::named && !core.is_empty())
	{
		return split_named_own_core(frame, layout, core, own_core);
	}
	return split_trailing_own_core(layout, core, own_core);
}

} // namespace cpu
} // namespace rexlib
