// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>

#include <backends/cpu/loops/layouts/index_operands.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/platform/assert.hpp>

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cpu
{

namespace
{

void check_operands(
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	span<const core_dimensions_descriptor> input_cores
)
{
	if (output_descriptors.empty())
	{
		throw std::invalid_argument(
			"batched_core_layout_plan: At least one output operand is needed."
		);
	}
	if (input_cores.size() != input_descriptors.size())
	{
		throw std::invalid_argument(
			"batched_core_layout_plan: Every input operand needs a core, and only "
			"they do."
		);
	}
}

bool carries_core(span<const std::size_t> core_inputs, std::size_t input)
{
	return std::find(core_inputs.begin(), core_inputs.end(), input) !=
		core_inputs.end();
}

/**
 * @brief Split the core of its own off an input, leaving its batch axes.
 */
strided_layout split_own_core(
	const strided_layout &layout,
	const core_dimensions_descriptor &core,
	operand_core &own_core
)
{
	if (core.has_run())
	{
		throw std::invalid_argument(
			"batched_core_layout_plan: An input with a core of its own cannot "
			"lead it with a run of axes."
		);
	}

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
 * @brief Add the batch axes of an aligned operand to the batch layout, with
 * its offset.
 */
void add_batch_operand(
	const core_frame &frame,
	const strided_layout &aligned,
	joint_layout_builder &builder
)
{
	std::vector<std::ptrdiff_t> strides;
	aligned.get_strides(strides);

	const auto extents = frame.get_batch_extents();
	const auto batch_strides = frame.select_batch(make_span(strides));
	builder.add_operand(
		make_span(extents),
		make_span(batch_strides),
		aligned.get_offset()
	);
}

/**
 * @brief Add the core axes of an aligned operand to the core layout,
 * without its offset.
 */
void add_core_operand(
	const core_frame &frame,
	const strided_layout &aligned,
	joint_layout_builder &builder
)
{
	std::vector<std::ptrdiff_t> strides;
	aligned.get_strides(strides);

	const auto extents = frame.get_core_extents();
	const auto core_strides = frame.select_core(make_span(strides));
	builder.add_operand(make_span(extents), make_span(core_strides), 0);
}

/**
 * @brief The axes of the result along which every input with a core of its
 * own holds a single value.
 */
std::vector<std::size_t> find_shared_axes(
	const core_frame &frame,
	span<const strided_layout> own_core_batches
)
{
	const auto rank = frame.get_frame_extents().size();
	std::vector<bool> shared(rank, true);

	std::vector<std::size_t> extents;
	for (const auto &batch : own_core_batches)
	{
		frame.embed(batch, false).get_extents(extents);
		for (std::size_t axis = 0; axis < rank; ++axis)
		{
			shared[axis] = shared[axis] && extents[axis] == 1;
		}
	}

	std::vector<std::size_t> result;
	for (std::size_t axis = 0; axis < rank; ++axis)
	{
		if (shared[axis])
		{
			result.push_back(axis);
		}
	}
	return result;
}

void add_core_index(
	const core_frame& /*frame*/,
	span<const strided_layout> /*own_core_batches*/,
	joint_layout_builder& /*batch_builder*/,
	joint_layout_builder& /*core_builder*/,
	no_index_tag
) noexcept
{
	// No index to be added.
}

void add_core_index(
	const core_frame &frame,
	span<const strided_layout> own_core_batches,
	joint_layout_builder &batch_builder,
	joint_layout_builder &core_builder,
	linear_index_tag
)
{
	const auto shared_axes = find_shared_axes(frame, own_core_batches);
	const auto strides = make_row_major_strides(
		frame.get_frame_extents(),
		make_span(shared_axes)
	);

	const auto counter = strided_layout::make_custom_layout(
		frame.get_frame_extents(),
		make_span(strides)
	);
	add_batch_operand(frame, counter, batch_builder);
	add_core_operand(frame, counter, core_builder);
}

void add_core_index(
	const core_frame &frame,
	span<const strided_layout> /*own_core_batches*/,
	joint_layout_builder& /*batch_builder*/,
	joint_layout_builder &core_builder,
	multidimensional_index_tag indexing
)
{
	const auto core_extents = frame.get_core_extents();
	add_index_operands(core_builder, make_span(core_extents), indexing);
}

/**
 * @brief Get the strides of an aligned operand along the core axes.
 */
std::vector<std::ptrdiff_t> select_core_strides(
	const core_frame &frame,
	const strided_layout &aligned
)
{
	std::vector<std::ptrdiff_t> strides;
	aligned.get_strides(strides);
	return frame.select_core(make_span(strides));
}

/**
 * @brief Make a core of at most three axes from its extents and strides.
 */
operand_core make_operand_core(
	span<const std::size_t> extents,
	span<const std::ptrdiff_t> strides
) noexcept
{
	REXLIB_ASSERT( extents.size() <= 3 );
	REXLIB_ASSERT( extents.size() == strides.size() );

	std::array<std::size_t, 3> core_extents{};
	std::array<std::ptrdiff_t, 3> core_strides{};
	for (std::size_t i = 0; i < extents.size(); ++i)
	{
		core_extents[i] = extents[i];
		core_strides[i] = strides[i];
	}
	return operand_core(extents.size(), core_extents, core_strides);
}

} // anonymous namespace

template <typename CoreIndexing>
batched_core_layout_plan::batched_core_layout_plan(
	core_frame frame,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	span<const core_dimensions_descriptor> input_cores,
	span<const std::size_t> core_inputs,
	CoreIndexing core_indexing
)
	: m_frame(std::move(frame))
	, m_input_core_extents(input_descriptors.size())
	, m_input_core_strides(input_descriptors.size())
	, m_batch_count(0)
	, m_core_count(0)
{
	check_operands(output_descriptors, input_descriptors, input_cores);

	const auto batch_extents = m_frame.get_batch_extents();
	const auto core_extents = m_frame.get_core_extents();

	joint_layout_builder batch_builder;
	joint_layout_builder core_builder;
	batch_builder.set_extents(make_span(batch_extents));
	core_builder.set_extents(make_span(core_extents));

	m_output_core_strides.reserve(output_descriptors.size());
	for (const auto &descriptor : output_descriptors)
	{
		const auto aligned = m_frame.align(descriptor.get_layout(), true);
		add_batch_operand(m_frame, aligned, batch_builder);
		add_core_operand(m_frame, aligned, core_builder);
		m_output_core_strides.push_back(
			select_core_strides(m_frame, aligned)
		);
	}

	std::vector<strided_layout> own_core_batches;
	for (std::size_t i = 0; i < input_descriptors.size(); ++i)
	{
		const auto &layout = input_descriptors[i].get_layout();
		if (carries_core(core_inputs, i))
		{
			const auto aligned =
				m_frame.align(layout, !input_cores[i].is_empty());
			add_batch_operand(m_frame, aligned, batch_builder);
			add_core_operand(m_frame, aligned, core_builder);
			m_input_core_extents[i] = core_extents;
			m_input_core_strides[i] = select_core_strides(m_frame, aligned);
		}
		else
		{
			operand_core own_core;
			own_core_batches.push_back(
				split_own_core(layout, input_cores[i], own_core)
			);
			add_batch_operand(
				m_frame,
				m_frame.align(own_core_batches.back(), false),
				batch_builder
			);
			for (std::size_t axis = 0; axis < own_core.get_rank(); ++axis)
			{
				m_input_core_extents[i].push_back(own_core.get_extent(axis));
				m_input_core_strides[i].push_back(own_core.get_stride(axis));
			}
		}
	}
	add_core_index(
		m_frame,
		make_span(own_core_batches),
		batch_builder,
		core_builder,
		core_indexing
	);

	m_batch_layout = batch_builder.build();
	m_core_layout = core_builder.build();
	m_batch_count = m_batch_layout.compute_element_count();
	m_core_count = m_core_layout.compute_element_count();
}

const core_frame& batched_core_layout_plan::get_frame() const noexcept
{
	return m_frame;
}

const joint_layout&
batched_core_layout_plan::get_batch_layout() const noexcept
{
	return m_batch_layout;
}

const joint_layout& batched_core_layout_plan::get_core_layout() const noexcept
{
	return m_core_layout;
}

std::size_t batched_core_layout_plan::get_batch_count() const noexcept
{
	return m_batch_count;
}

std::size_t batched_core_layout_plan::get_core_count() const noexcept
{
	return m_core_count;
}

span<const std::ptrdiff_t> batched_core_layout_plan::get_output_core_strides(
	std::size_t output
) const noexcept
{
	return make_span(m_output_core_strides[output]);
}

span<const std::size_t> batched_core_layout_plan::get_input_core_extents(
	std::size_t input
) const noexcept
{
	return make_span(m_input_core_extents[input]);
}

span<const std::ptrdiff_t> batched_core_layout_plan::get_input_core_strides(
	std::size_t input
) const noexcept
{
	return make_span(m_input_core_strides[input]);
}

operand_core
batched_core_layout_plan::get_output_core(std::size_t output) const noexcept
{
	const auto extents = m_frame.get_core_extents();
	return make_operand_core(
		make_span(extents),
		get_output_core_strides(output)
	);
}

operand_core
batched_core_layout_plan::get_input_core(std::size_t input) const noexcept
{
	return make_operand_core(
		get_input_core_extents(input),
		get_input_core_strides(input)
	);
}

#define REXLIB_INSTANTIATE_BATCHED_CORE_LAYOUT_PLAN(indexing) \
	template batched_core_layout_plan::batched_core_layout_plan( \
		core_frame, \
		span<const operand_descriptor>, \
		span<const operand_descriptor>, \
		span<const core_dimensions_descriptor>, \
		span<const std::size_t>, \
		indexing \
	)

REXLIB_INSTANTIATE_BATCHED_CORE_LAYOUT_PLAN(no_index_tag);
REXLIB_INSTANTIATE_BATCHED_CORE_LAYOUT_PLAN(linear_index_tag);
REXLIB_INSTANTIATE_BATCHED_CORE_LAYOUT_PLAN(multidimensional_index_tag);

#undef REXLIB_INSTANTIATE_BATCHED_CORE_LAYOUT_PLAN

} // namespace cpu
} // namespace rexlib
