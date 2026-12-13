// SPDX-License-Identifier: GPL-3.0-only

#include "fourier_plan.hpp"

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>

#include <algorithm>
#include <array>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

using extents_type = std::vector<std::size_t>;
using strides_type = std::vector<std::ptrdiff_t>;

void check_axes(span<const std::size_t> axes, std::size_t rank)
{
	if (axes.size() > fourier_transform_geometry::max_rank)
	{
		std::ostringstream oss;
		oss << "fourier_plan: A transform has at most "
			<< fourier_transform_geometry::max_rank << " axes, but "
			<< axes.size() << " were named.";
		throw std::invalid_argument(oss.str());
	}
	for (const auto axis : axes)
	{
		if (axis >= rank)
		{
			std::ostringstream oss;
			oss << "fourier_plan: Axis " << axis
				<< " is out of range for a rank of " << rank << ".";
			throw std::out_of_range(oss.str());
		}
	}
}

/**
 * @brief Count the samples reaching each transformed value.
 *
 * An empty axis has no transform, and is turned away as the CPU turns it
 * away.
 */
std::size_t count_samples(
	const extents_type &extents,
	span<const std::size_t> axes
)
{
	std::size_t result = 1;
	for (const auto axis : axes)
	{
		if (extents[axis] == 0)
		{
			std::ostringstream oss;
			oss << "fourier_plan: Axis " << axis
				<< " is empty, so there is no transform to perform along it.";
			throw std::invalid_argument(oss.str());
		}
		result *= extents[axis];
	}
	return result;
}

/// The axes sorted from the largest stride to the smallest, ties by axis.
std::vector<std::size_t> order_by_stride(
	std::vector<std::size_t> axes,
	const strides_type &strides
)
{
	std::stable_sort(
		axes.begin(),
		axes.end(),
		[&strides](std::size_t left, std::size_t right)
		{
			return strides[left] > strides[right];
		}
	);
	return axes;
}

/**
 * @brief Tell whether the strides of the transformed axes, outermost first,
 * nest as the advanced layout describes them.
 */
bool nests(
	const std::vector<std::size_t> &order,
	const extents_type &extents,
	const strides_type &strides
)
{
	for (std::size_t i = 0; i < order.size(); ++i)
	{
		const auto stride = strides[order[i]];
		if (stride <= 0)
		{
			return false;
		}
		if (i + 1 < order.size())
		{
			const auto inner = strides[order[i + 1]];
			if (inner <= 0 || stride % inner != 0 ||
				static_cast<std::size_t>(stride / inner) <
					extents[order[i + 1]])
			{
				return false;
			}
		}
	}
	return true;
}

/**
 * @brief The groups of batch axes, innermost first, along which strides
 * coalesce: each axis outside the first of a group is the extent of the one
 * inside it times its stride.
 */
std::vector<std::vector<std::size_t>> group_axes(
	const std::vector<std::size_t> &inner_first,
	const extents_type &extents,
	const strides_type &strides
)
{
	std::vector<std::vector<std::size_t>> result;
	for (const auto axis : inner_first)
	{
		if (!result.empty())
		{
			const auto inner = result.back().back();
			if (strides[axis] ==
				strides[inner] * static_cast<std::ptrdiff_t>(extents[inner]))
			{
				result.back().push_back(axis);
				continue;
			}
		}
		result.push_back({ axis });
	}
	return result;
}

bool coalesces(
	const std::vector<std::size_t> &group,
	const extents_type &extents,
	const strides_type &strides
)
{
	if (strides[group.front()] <= 0)
	{
		return false;
	}
	for (std::size_t i = 1; i < group.size(); ++i)
	{
		const auto inner = group[i - 1];
		if (strides[group[i]] !=
			strides[inner] * static_cast<std::ptrdiff_t>(extents[inner]))
		{
			return false;
		}
	}
	return true;
}

std::size_t count_elements(
	const std::vector<std::size_t> &axes,
	const extents_type &extents
)
{
	std::size_t result = 1;
	for (const auto axis : axes)
	{
		result *= extents[axis];
	}
	return result;
}

fourier_side_geometry make_side(
	const std::vector<std::size_t> &order,
	const extents_type &extents,
	const strides_type &strides,
	const std::vector<std::size_t> &batch_group
)
{
	std::array<std::int64_t, 3> embed = {{ 1, 1, 1 }};
	embed[0] = static_cast<std::int64_t>(extents[order[0]]);
	for (std::size_t i = 1; i < order.size(); ++i)
	{
		embed[i] = strides[order[i - 1]] / strides[order[i]];
	}
	const auto stride = static_cast<std::int64_t>(strides[order.back()]);
	// A batch of one is given the distance just past the transform, so that
	// equal transforms have equal descriptions.
	const auto distance = batch_group.empty()
		? static_cast<std::int64_t>(strides[order[0]]) * embed[0]
		: static_cast<std::int64_t>(strides[batch_group.front()]);
	return fourier_side_geometry(embed, stride, distance);
}

/// Where a launch starts, its position along the host's axes taken from its
/// index, innermost axis first.
std::int64_t walk_host_axes(
	std::size_t launch,
	std::int64_t offset,
	const std::vector<std::size_t> &extents,
	const std::vector<std::int64_t> &strides
) noexcept
{
	for (std::size_t axis = 0; axis < extents.size(); ++axis)
	{
		const auto position = launch % extents[axis];
		launch /= extents[axis];
		offset += static_cast<std::int64_t>(position) * strides[axis];
	}
	return offset;
}

kernel_layout make_pair_layout(
	const extents_type &extents,
	const strides_type &destination_strides,
	std::ptrdiff_t destination_offset,
	std::size_t destination_element_size,
	const strides_type &source_strides,
	std::ptrdiff_t source_offset,
	std::size_t source_element_size
)
{
	joint_layout_builder builder;
	builder.set_extents(make_span(extents));
	builder.add_operand(
		make_span(extents),
		make_span(destination_strides),
		destination_offset
	);
	builder.add_operand(
		make_span(extents),
		make_span(source_strides),
		source_offset
	);
	const std::array<std::size_t, 2> element_sizes = {{
		destination_element_size,
		source_element_size
	}};
	return kernel_layout(builder.build(), make_span(element_sizes));
}

} // anonymous namespace

fourier_plan::fourier_plan(
	const strided_layout &output,
	const strided_layout &input,
	span<const std::size_t> axes,
	std::size_t output_element_size,
	std::size_t input_element_size
)
	: m_sample_count(1)
	, m_source(fourier_buffer::input)
	, m_destination(fourier_buffer::output)
	, m_launch_count(0)
	, m_source_offset(0)
	, m_destination_offset(0)
	, m_copy_in_destination(fourier_buffer::output)
	, m_scratch_size(0)
{
	extents_type extents;
	extents_type input_extents;
	strides_type output_strides;
	strides_type input_strides;
	output.get_extents(extents);
	input.get_extents(input_extents);
	output.get_strides(output_strides);
	input.get_strides(input_strides);
	const auto output_offset = output.get_offset();
	const auto input_offset = input.get_offset();

	if (extents != input_extents)
	{
		throw std::invalid_argument(
			"fourier_plan: A transform that neither stores nor reads a half "
			"spectrum leaves the extents as it found them, but the two "
			"operands do not have the same ones."
		);
	}
	check_axes(axes, extents.size());
	m_sample_count = count_samples(extents, axes);

	m_output_layout = make_pair_layout(
		extents,
		output_strides,
		output_offset,
		output_element_size,
		output_strides,
		output_offset,
		output_element_size
	);
	if (output.compute_element_count() == 0)
	{
		return;
	}

	std::vector<std::size_t> transformed;
	std::vector<std::size_t> batch;
	for (std::size_t axis = 0; axis < extents.size(); ++axis)
	{
		if (extents[axis] < 2)
		{
			continue;
		}
		const auto named =
			std::find(axes.begin(), axes.end(), axis) != axes.end();
		(named ? transformed : batch).push_back(axis);
	}

	if (transformed.empty())
	{
		m_copy_in = make_pair_layout(
			extents,
			output_strides,
			output_offset,
			output_element_size,
			input_strides,
			input_offset,
			input_element_size
		);
		return;
	}

	// The order of the transformed axes is the output's where the output
	// can be transformed where it is, the input's where the input can, and
	// row-major otherwise. A complex transform is separable, so the order
	// changes nothing but where the elements are read.
	const bool real_input = input_element_size != output_element_size;
	auto order = order_by_stride(transformed, output_strides);
	const bool output_direct = nests(order, extents, output_strides);
	bool input_direct = false;
	const strides_type *reference = nullptr;
	if (output_direct)
	{
		reference = &output_strides;
		input_direct = !real_input && nests(order, extents, input_strides);
	}
	else if (!real_input)
	{
		auto input_order = order_by_stride(transformed, input_strides);
		if (nests(input_order, extents, input_strides))
		{
			order = std::move(input_order);
			reference = &input_strides;
			input_direct = true;
		}
	}
	if (reference == nullptr)
	{
		order = transformed;
	}

	// The batch axes, outermost first, in the order of the reference.
	auto batch_order = reference != nullptr
		? order_by_stride(batch, *reference)
		: batch;

	// A staging buffer: dense, transformed axes innermost.
	strides_type dense(extents.size(), 0);
	std::ptrdiff_t next_stride = 1;
	for (auto it = order.rbegin(); it != order.rend(); ++it)
	{
		dense[*it] = next_stride;
		next_stride *= static_cast<std::ptrdiff_t>(extents[*it]);
	}
	for (auto it = batch_order.rbegin(); it != batch_order.rend(); ++it)
	{
		dense[*it] = next_stride;
		next_stride *= static_cast<std::ptrdiff_t>(extents[*it]);
	}
	const auto &reference_strides =
		reference != nullptr ? *reference : dense;

	// The library's batch: the coalesced group of the reference with most
	// elements, among those with a positive stride.
	const std::vector<std::size_t> batch_inner_first(
		batch_order.rbegin(),
		batch_order.rend()
	);
	std::vector<std::size_t> batch_group;
	for (const auto &group :
		group_axes(batch_inner_first, extents, reference_strides))
	{
		if (reference_strides[group.front()] > 0 &&
			count_elements(group, extents) >
				count_elements(batch_group, extents))
		{
			batch_group = group;
		}
	}
	if (input_direct && !batch_group.empty() &&
		!coalesces(batch_group, extents, input_strides))
	{
		input_direct = false;
	}

	// Where the transform reads and writes, and what is copied around it.
	const auto scratch_bytes = static_cast<std::size_t>(next_stride) *
		output_element_size;
	m_destination = output_direct
		? fourier_buffer::output
		: fourier_buffer::scratch;
	if (input_direct)
	{
		m_source = fourier_buffer::input;
	}
	else
	{
		m_source = m_destination;
		m_copy_in_destination = m_destination;
		m_copy_in = output_direct
			? make_pair_layout(
				extents,
				output_strides,
				output_offset,
				output_element_size,
				input_strides,
				input_offset,
				input_element_size
			)
			: make_pair_layout(
				extents,
				dense,
				0,
				output_element_size,
				input_strides,
				input_offset,
				input_element_size
			);
	}
	if (!output_direct)
	{
		m_copy_out = make_pair_layout(
			extents,
			output_strides,
			output_offset,
			output_element_size,
			dense,
			0,
			output_element_size
		);
		m_scratch_size = scratch_bytes;
	}

	const auto side_strides = [&](fourier_buffer buffer) -> const strides_type&
	{
		switch (buffer)
		{
		case fourier_buffer::input: return input_strides;
		case fourier_buffer::output: return output_strides;
		case fourier_buffer::scratch:
		default: return dense;
		}
	};
	const auto side_offset = [&](fourier_buffer buffer) -> std::int64_t
	{
		switch (buffer)
		{
		case fourier_buffer::input:
			return static_cast<std::int64_t>(input_offset) *
				static_cast<std::int64_t>(input_element_size);
		case fourier_buffer::output:
			return static_cast<std::int64_t>(output_offset) *
				static_cast<std::int64_t>(output_element_size);
		case fourier_buffer::scratch:
		default: return 0;
		}
	};
	const auto &source_strides = side_strides(m_source);
	const auto &destination_strides = side_strides(m_destination);

	std::array<std::int64_t, 3> transform_extents = {{ 1, 1, 1 }};
	for (std::size_t i = 0; i < order.size(); ++i)
	{
		transform_extents[i] = static_cast<std::int64_t>(extents[order[i]]);
	}
	m_geometry.emplace(
		order.size(),
		transform_extents,
		static_cast<std::int64_t>(count_elements(batch_group, extents)),
		make_side(order, extents, source_strides, batch_group),
		make_side(order, extents, destination_strides, batch_group)
	);

	// Every other batch axis is walked by the host.
	const auto element_size = static_cast<std::int64_t>(output_element_size);
	m_source_offset = side_offset(m_source);
	m_destination_offset = side_offset(m_destination);
	m_launch_count = 1;
	for (const auto axis : batch_inner_first)
	{
		if (std::find(batch_group.begin(), batch_group.end(), axis) !=
			batch_group.end())
		{
			continue;
		}
		m_host_extents.push_back(extents[axis]);
		m_host_source_strides.push_back(source_strides[axis] * element_size);
		m_host_destination_strides.push_back(
			destination_strides[axis] * element_size
		);
		m_launch_count *= extents[axis];
	}
}

std::size_t fourier_plan::get_sample_count() const noexcept
{
	return m_sample_count;
}

const fourier_transform_geometry*
fourier_plan::get_geometry() const noexcept
{
	return m_geometry ? &*m_geometry : nullptr;
}

fourier_buffer fourier_plan::get_transform_source() const noexcept
{
	return m_source;
}

fourier_buffer fourier_plan::get_transform_destination() const noexcept
{
	return m_destination;
}

std::size_t fourier_plan::get_launch_count() const noexcept
{
	return m_launch_count;
}

std::int64_t fourier_plan::get_source_offset(
	std::size_t launch
) const noexcept
{
	return walk_host_axes(
		launch,
		m_source_offset,
		m_host_extents,
		m_host_source_strides
	);
}

std::int64_t fourier_plan::get_destination_offset(
	std::size_t launch
) const noexcept
{
	return walk_host_axes(
		launch,
		m_destination_offset,
		m_host_extents,
		m_host_destination_strides
	);
}

const kernel_layout* fourier_plan::get_copy_in() const noexcept
{
	return m_copy_in ? &*m_copy_in : nullptr;
}

fourier_buffer fourier_plan::get_copy_in_destination() const noexcept
{
	return m_copy_in_destination;
}

const kernel_layout* fourier_plan::get_copy_out() const noexcept
{
	return m_copy_out ? &*m_copy_out : nullptr;
}

const kernel_layout& fourier_plan::get_output_layout() const noexcept
{
	return *m_output_layout;
}

std::size_t fourier_plan::get_scratch_size() const noexcept
{
	return m_scratch_size;
}

} // namespace cuda
} // namespace rexlib
