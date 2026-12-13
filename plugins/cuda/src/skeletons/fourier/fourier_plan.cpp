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

/**
 * @brief Check that a half spectrum holds what its signal implies: half of
 * the halved axis and one more, and every other axis whole.
 */
void check_half_spectrum(
	const extents_type &signal,
	const extents_type &spectrum,
	std::size_t halved
)
{
	for (std::size_t axis = 0; axis < signal.size(); ++axis)
	{
		const auto expected = axis == halved
			? signal[axis] / 2 + 1
			: signal[axis];
		if (spectrum[axis] != expected)
		{
			std::ostringstream oss;
			oss << "fourier_plan: Along axis " << axis
				<< " a signal of " << signal[axis]
				<< " samples has a half spectrum of " << expected
				<< " elements, but it has " << spectrum[axis] << ".";
			throw std::invalid_argument(oss.str());
		}
	}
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

/**
 * @brief Check the extents the kind of a transform implies: equal for a
 * complex transform, a half spectrum of the signal along the last axis
 * named otherwise.
 */
void check_extents(
	fourier_transform_kind kind,
	const extents_type &signal,
	const extents_type &spectrum,
	span<const std::size_t> axes
)
{
	if (kind == fourier_transform_kind::complex_to_complex)
	{
		if (signal != spectrum)
		{
			throw std::invalid_argument(
				"fourier_plan: A transform that neither stores nor reads a "
				"half spectrum leaves the extents as it found them, but the "
				"two operands do not have the same ones."
			);
		}
		check_axes(axes, signal.size());
		return;
	}
	if (axes.empty())
	{
		throw std::invalid_argument(
			"fourier_plan: A transform to or from a half spectrum halves the "
			"last axis named, but no axis was named."
		);
	}
	if (signal.size() != spectrum.size())
	{
		throw std::invalid_argument(
			"fourier_plan: A half spectrum has the rank of its signal, but "
			"the two operands do not have the same rank."
		);
	}
	check_axes(axes, signal.size());
	check_half_spectrum(signal, spectrum, axes.back());
}

/// Split the axes of more than one element, other than the halved one, into
/// those transformed and the batch, both in the order of the axes.
void split_axes(
	const extents_type &extents,
	span<const std::size_t> axes,
	std::size_t halved,
	std::vector<std::size_t> &transformed,
	std::vector<std::size_t> &batch
)
{
	for (std::size_t axis = 0; axis < extents.size(); ++axis)
	{
		if (axis == halved || extents[axis] < 2)
		{
			continue;
		}
		const auto named =
			std::find(axes.begin(), axes.end(), axis) != axes.end();
		(named ? transformed : batch).push_back(axis);
	}
}

/// The order of the transformed axes, outermost first, and the operands
/// that can be transformed where they are in it.
struct order_choice
{
	std::vector<std::size_t> order;
	/// The strides the order follows, or null for row-major.
	const strides_type *reference = nullptr;
	bool output_direct = false;
	bool input_direct = false;
};

/// The order of the transformed axes is the output's where the output can
/// be transformed where it is, the input's where the input can, and
/// row-major otherwise. A complex transform is separable, so the order
/// changes nothing but where the elements are read. The halved axis of a
/// real transform is the innermost of the library's layout, whatever the
/// strides. A staged input is staged whatever its strides.
order_choice choose_order(
	const std::vector<std::size_t> &transformed,
	std::size_t halved,
	const extents_type &output_extents,
	const extents_type &input_extents,
	const strides_type &output_strides,
	const strides_type &input_strides,
	bool input_staged
)
{
	const auto order_by = [&transformed, halved, &output_extents](
		const strides_type *strides
	)
	{
		auto order = strides != nullptr
			? order_by_stride(transformed, *strides)
			: transformed;
		if (halved < output_extents.size())
		{
			order.push_back(halved);
		}
		return order;
	};

	order_choice result;
	result.order = order_by(&output_strides);
	result.output_direct = nests(result.order, output_extents, output_strides);
	if (result.output_direct)
	{
		result.reference = &output_strides;
		result.input_direct = !input_staged &&
			nests(result.order, input_extents, input_strides);
		return result;
	}

	if (!input_staged)
	{
		auto input_order = order_by(&input_strides);
		if (nests(input_order, input_extents, input_strides))
		{
			result.order = std::move(input_order);
			result.reference = &input_strides;
			result.input_direct = true;
			return result;
		}
	}

	result.order = order_by(nullptr);
	return result;
}

/// The strides of a dense staging buffer: the transformed axes innermost,
/// in their order, then the batch axes. @p count is set to its elements.
strides_type make_dense_strides(
	const std::vector<std::size_t> &order,
	const std::vector<std::size_t> &batch_order,
	const extents_type &extents,
	std::size_t &count
)
{
	strides_type result(extents.size(), 0);
	std::ptrdiff_t next = 1;
	for (auto it = order.rbegin(); it != order.rend(); ++it)
	{
		result[*it] = next;
		next *= static_cast<std::ptrdiff_t>(extents[*it]);
	}
	for (auto it = batch_order.rbegin(); it != batch_order.rend(); ++it)
	{
		result[*it] = next;
		next *= static_cast<std::ptrdiff_t>(extents[*it]);
	}
	count = static_cast<std::size_t>(next);
	return result;
}

/// The strides of a buffer dense in complex elements, seen as real: the
/// halved axis keeps its stride of one and every other doubles, so each
/// line of the half spectrum holds the signal's line, padded.
strides_type make_real_view(const strides_type &dense, std::size_t halved)
{
	strides_type result(dense.size(), 0);
	for (std::size_t axis = 0; axis < dense.size(); ++axis)
	{
		result[axis] = axis == halved ? 1 : 2 * dense[axis];
	}
	return result;
}

/// The library's batch: the coalesced group of the reference with most
/// elements, among those with a positive stride.
std::vector<std::size_t> choose_batch_group(
	const std::vector<std::size_t> &batch_inner_first,
	const extents_type &extents,
	const strides_type &reference
)
{
	std::vector<std::size_t> result;
	for (const auto &group :
		group_axes(batch_inner_first, extents, reference))
	{
		if (reference[group.front()] > 0 &&
			count_elements(group, extents) > count_elements(result, extents))
		{
			result = group;
		}
	}
	return result;
}

/// The batch axes the library's batch leaves to the host, innermost first.
std::vector<std::size_t> list_host_axes(
	const std::vector<std::size_t> &batch_inner_first,
	const std::vector<std::size_t> &batch_group
)
{
	std::vector<std::size_t> result;
	for (const auto axis : batch_inner_first)
	{
		if (std::find(batch_group.begin(), batch_group.end(), axis) ==
			batch_group.end())
		{
			result.push_back(axis);
		}
	}
	return result;
}

/// Tell whether a real side starts each launch on a whole complex element:
/// its offset and its strides along the axes the host walks are even.
bool starts_on_complex(
	std::ptrdiff_t offset,
	const strides_type &strides,
	const std::vector<std::size_t> &host_axes
)
{
	if (offset % 2 != 0)
	{
		return false;
	}
	return std::all_of(
		host_axes.begin(),
		host_axes.end(),
		[&strides](std::size_t axis)
		{
			return strides[axis] % 2 == 0;
		}
	);
}

/// The strides and the offset in bytes of each buffer a transform may read
/// or write, indexed by @ref fourier_buffer, the scratch seen as complex or
/// as real.
struct operand_sides
{
	std::array<const strides_type*, 3> strides;
	const strides_type *real_scratch;
	std::array<std::int64_t, 3> offsets;

	const strides_type& get_strides(
		fourier_buffer buffer,
		bool real_side
	) const noexcept
	{
		if (buffer == fourier_buffer::scratch && real_side)
		{
			return *real_scratch;
		}
		return *strides[static_cast<std::size_t>(buffer)];
	}

	std::int64_t get_offset(fourier_buffer buffer) const noexcept
	{
		return offsets[static_cast<std::size_t>(buffer)];
	}
};

/// An operand of a transform, as a plan reads it.
struct fourier_operand
{
	extents_type extents;
	strides_type strides;
	std::ptrdiff_t offset = 0;
	std::size_t element_size = 0;
};

fourier_operand read_operand(
	const strided_layout &layout,
	std::size_t element_size
)
{
	fourier_operand result;
	layout.get_extents(result.extents);
	layout.get_strides(result.strides);
	result.offset = layout.get_offset();
	result.element_size = element_size;
	return result;
}

/// A dense staging buffer in elements of the half spectrum, seen as complex
/// and as real, and its size in bytes.
struct scratch_layout
{
	strides_type complex;
	strides_type real;
	std::size_t bytes = 0;
};

scratch_layout make_scratch(
	const std::vector<std::size_t> &order,
	const std::vector<std::size_t> &batch_order,
	const extents_type &spectrum,
	std::size_t halved,
	std::size_t complex_size
)
{
	scratch_layout result;
	std::size_t count = 0;
	result.complex = make_dense_strides(order, batch_order, spectrum, count);
	result.real = make_real_view(result.complex, halved);
	result.bytes = count * complex_size;
	return result;
}

/// Tell whether an operand the order nests is transformed where it is: its
/// strides coalesce along the library's batch and, for a real side of a
/// real transform, each launch starts on a whole complex element.
bool is_direct(
	bool nested,
	const fourier_operand &operand,
	bool real_side,
	const extents_type &extents,
	const std::vector<std::size_t> &batch_group,
	const std::vector<std::size_t> &host_axes
)
{
	if (!nested)
	{
		return false;
	}
	if (!batch_group.empty() &&
		!coalesces(batch_group, extents, operand.strides))
	{
		return false;
	}
	return !real_side ||
		starts_on_complex(operand.offset, operand.strides, host_axes);
}

/// Where a transform reads and writes, and what is copied around it.
struct staging_plan
{
	fourier_buffer source = fourier_buffer::input;
	fourier_buffer destination = fourier_buffer::output;
	fourier_buffer copy_in_destination = fourier_buffer::output;
	std::optional<kernel_layout> copy_in;
	std::optional<kernel_layout> copy_out;
	bool is_copy_in_scaled = false;
	std::size_t scratch_size = 0;
};

/// A real transform stages through the scratch alone; a complex one widens
/// a real input into the output when the output is transformed where it
/// is. A staged input enters the scratch as itself: real into its real
/// view, complex into its complex one. A half spectrum's copy carries the
/// scale.
staging_plan plan_staging(
	const fourier_operand &output,
	const fourier_operand &input,
	fourier_transform_kind kind,
	bool input_direct,
	bool output_direct,
	const scratch_layout &scratch
)
{
	const bool real_input = kind == fourier_transform_kind::real_to_complex;
	const bool real_output = kind == fourier_transform_kind::complex_to_real;
	const auto complex_size = std::max(output.element_size, input.element_size);

	staging_plan result;
	result.destination = output_direct
		? fourier_buffer::output
		: fourier_buffer::scratch;
	if (!output_direct)
	{
		result.copy_out = make_pair_layout(
			output.extents,
			output.strides,
			output.offset,
			output.element_size,
			real_output ? scratch.real : scratch.complex,
			0,
			output.element_size
		);
		result.scratch_size = scratch.bytes;
	}
	if (input_direct)
	{
		return result;
	}

	const bool into_output = output_direct &&
		kind == fourier_transform_kind::complex_to_complex;
	result.source = into_output
		? fourier_buffer::output
		: fourier_buffer::scratch;
	result.copy_in_destination = result.source;
	result.is_copy_in_scaled = real_output;
	if (into_output)
	{
		result.copy_in = make_pair_layout(
			input.extents,
			output.strides,
			output.offset,
			output.element_size,
			input.strides,
			input.offset,
			input.element_size
		);
		return result;
	}
	result.copy_in = make_pair_layout(
		input.extents,
		real_input ? scratch.real : scratch.complex,
		0,
		real_input ? input.element_size : complex_size,
		input.strides,
		input.offset,
		input.element_size
	);
	result.scratch_size = scratch.bytes;
	return result;
}

/// The size of an element of a side of a transform, in bytes.
std::int64_t side_element_size(bool real_side, std::size_t complex_size)
{
	const auto size = static_cast<std::int64_t>(complex_size);
	return real_side ? size / 2 : size;
}

} // anonymous namespace

fourier_plan::fourier_plan(
	const strided_layout &output,
	const strided_layout &input,
	span<const std::size_t> axes,
	std::size_t output_element_size,
	std::size_t input_element_size,
	fourier_transform_kind kind
)
	: m_sample_count(1)
	, m_source(fourier_buffer::input)
	, m_destination(fourier_buffer::output)
	, m_launch_count(0)
	, m_source_offset(0)
	, m_destination_offset(0)
	, m_copy_in_destination(fourier_buffer::output)
	, m_is_copy_in_scaled(false)
	, m_scratch_size(0)
{
	const auto out = read_operand(output, output_element_size);
	const auto in = read_operand(input, input_element_size);

	// The signal is the side that is not a half spectrum; along the halved
	// axis, the last one named, the spectrum holds half of it and one more.
	const bool real_input = kind == fourier_transform_kind::real_to_complex;
	const bool real_output = kind == fourier_transform_kind::complex_to_real;
	const bool real_kind = kind != fourier_transform_kind::complex_to_complex;
	const auto &extents = real_input ? in.extents : out.extents;
	const auto &spectrum_extents = real_input ? out.extents : in.extents;
	check_extents(kind, extents, spectrum_extents, axes);
	m_sample_count = count_samples(extents, axes);
	const std::size_t halved = real_kind ? axes.back() : extents.size();

	m_output_layout = make_pair_layout(
		out.extents,
		out.strides,
		out.offset,
		out.element_size,
		out.strides,
		out.offset,
		out.element_size
	);
	if (output.compute_element_count() == 0)
	{
		return;
	}

	// The halved axis is transformed whatever its extent.
	std::vector<std::size_t> transformed;
	std::vector<std::size_t> batch;
	split_axes(extents, axes, halved, transformed, batch);
	if (transformed.empty() && !real_kind)
	{
		m_copy_in = make_pair_layout(
			extents,
			out.strides,
			out.offset,
			out.element_size,
			in.strides,
			in.offset,
			in.element_size
		);
		return;
	}

	// Staged whatever its strides: a real input to a complex transform, and
	// a half spectrum.
	const bool input_staged = real_output ||
		(!real_kind && in.element_size != out.element_size);
	const auto choice = choose_order(
		transformed,
		halved,
		out.extents,
		in.extents,
		out.strides,
		in.strides,
		input_staged
	);
	const auto &order = choice.order;

	// The batch axes, outermost first, in the order of the reference.
	const auto batch_order = choice.reference != nullptr
		? order_by_stride(batch, *choice.reference)
		: batch;
	const auto complex_size = std::max(out.element_size, in.element_size);
	const auto scratch = make_scratch(
		order,
		batch_order,
		spectrum_extents,
		halved,
		complex_size
	);
	const auto &reference_strides =
		choice.reference != nullptr ? *choice.reference : scratch.complex;

	const std::vector<std::size_t> batch_inner_first(
		batch_order.rbegin(),
		batch_order.rend()
	);
	const auto batch_group =
		choose_batch_group(batch_inner_first, extents, reference_strides);
	const auto host_axes = list_host_axes(batch_inner_first, batch_group);
	auto staging = plan_staging(
		out,
		in,
		kind,
		is_direct(
			choice.input_direct,
			in,
			real_input,
			extents,
			batch_group,
			host_axes
		),
		is_direct(
			choice.output_direct,
			out,
			real_output,
			extents,
			batch_group,
			host_axes
		),
		scratch
	);
	m_source = staging.source;
	m_destination = staging.destination;
	m_copy_in_destination = staging.copy_in_destination;
	m_copy_in = std::move(staging.copy_in);
	m_copy_out = std::move(staging.copy_out);
	m_is_copy_in_scaled = staging.is_copy_in_scaled;
	m_scratch_size = staging.scratch_size;

	// Each side of the transform, as it is seen: a real side of a real
	// transform reads the scratch as real, every other side as complex.
	const operand_sides sides = {
		{ &in.strides, &out.strides, &scratch.complex },
		&scratch.real,
		{
			static_cast<std::int64_t>(in.offset) *
				static_cast<std::int64_t>(in.element_size),
			static_cast<std::int64_t>(out.offset) *
				static_cast<std::int64_t>(out.element_size),
			0,
		},
	};
	const auto &source_strides = sides.get_strides(m_source, real_input);
	const auto &destination_strides =
		sides.get_strides(m_destination, real_output);

	std::array<std::int64_t, 3> transform_extents = {{ 1, 1, 1 }};
	for (std::size_t i = 0; i < order.size(); ++i)
	{
		transform_extents[i] = static_cast<std::int64_t>(extents[order[i]]);
	}
	m_geometry.emplace(
		kind,
		order.size(),
		transform_extents,
		static_cast<std::int64_t>(count_elements(batch_group, extents)),
		make_side(order, in.extents, source_strides, batch_group),
		make_side(order, out.extents, destination_strides, batch_group)
	);

	// Every other batch axis is walked by the host.
	const auto source_element_size =
		side_element_size(real_input, complex_size);
	const auto destination_element_size =
		side_element_size(real_output, complex_size);
	m_source_offset = sides.get_offset(m_source);
	m_destination_offset = sides.get_offset(m_destination);
	m_launch_count = 1;
	for (const auto axis : host_axes)
	{
		m_host_extents.push_back(extents[axis]);
		m_host_source_strides.push_back(
			source_strides[axis] * source_element_size
		);
		m_host_destination_strides.push_back(
			destination_strides[axis] * destination_element_size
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

bool fourier_plan::is_copy_in_scaled() const noexcept
{
	return m_is_copy_in_scaled;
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
