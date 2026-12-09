// SPDX-License-Identifier: GPL-3.0-only

#include "placed_operand.hpp"

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/transfer.hpp>

#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The value of the elements of a base its view does not reach.
constexpr int sentinel = 77;

/// A base in host memory with every element set to the sentinel.
array make_host_base(
	numerical_type type,
	const std::vector<std::size_t> &extents,
	const execution_context &host_context
)
{
	auto result = empty(
		make_contiguous_array_descriptor(make_span(extents), type),
		memory_resource_affinity::host,
		host_context
	);
	fill(result, scalar_value(sentinel), host_context);
	return result;
}

/// Copy a base in host memory into the memory of a placement.
array move_to_memory(
	array host_base,
	operand_placement::memory memory_kind,
	const execution_context &context
)
{
	switch (memory_kind)
	{
	case operand_placement::memory::device:
		return transfer_copy(
			host_base,
			memory_resource_affinity::device,
			context
		);
	case operand_placement::memory::host:
		return transfer_copy(host_base, memory_resource_affinity::host, context);
	case operand_placement::memory::foreign_host:
		break;
	}

	return host_base;
}

void list_positions(
	std::vector<std::size_t> &positions,
	const std::vector<std::size_t> &extents,
	const std::vector<std::ptrdiff_t> &strides,
	std::size_t axis,
	std::ptrdiff_t position
)
{
	if (axis == extents.size())
	{
		positions.push_back(static_cast<std::size_t>(position));
		return;
	}

	for (std::size_t i = 0; i < extents[axis]; ++i)
	{
		list_positions(
			positions,
			extents,
			strides,
			axis + 1,
			position + static_cast<std::ptrdiff_t>(i) * strides[axis]
		);
	}
}

} // anonymous namespace

placed_operand::placed_operand(
	const array &values,
	span<const std::size_t> extents,
	const operand_placement &placement,
	const execution_context &context,
	const execution_context &host_context
)
{
	auto host_base = make_host_base(
		values.get_descriptor().get_data_type(),
		placement.get_base_extents(extents),
		host_context
	);
	auto value_view = placement.make_value_view(host_base, extents);
	copy(values, host_context, &value_view);

	m_base = move_to_memory(
		std::move(host_base),
		placement.get_memory(),
		context
	);
	m_view = placement.make_view(m_base, extents);
}

placed_operand::placed_operand(
	numerical_type type,
	span<const std::size_t> extents,
	const operand_placement &placement,
	const execution_context &context,
	const execution_context &host_context
)
	: m_base(
		move_to_memory(
			make_host_base(
				type,
				placement.get_base_extents(extents),
				host_context
			),
			placement.get_memory(),
			context
		)
	)
	, m_view(placement.make_view(m_base, extents))
{
}

placed_operand::placed_operand(array base)
	: m_base(std::move(base))
	, m_view(m_base.share())
{
}

array& placed_operand::get_view() noexcept
{
	return m_view;
}

const array& placed_operand::get_view() const noexcept
{
	return m_view;
}

const array& placed_operand::get_base() const noexcept
{
	return m_base;
}

std::vector<unsigned char> placed_operand::read_base(
	const execution_context &context
) const
{
	const auto &descriptor = m_base.get_descriptor();
	const auto size =
		get_size(descriptor.get_data_type()) *
		descriptor.get_layout().compute_element_count();
	if (size == 0)
	{
		return {};
	}

	const auto readable = to_host_copy(m_base, context);
	const auto *data = static_cast<const unsigned char*>(
		get_host_data(const_array_ref(readable))
	);
	return std::vector<unsigned char>(data, data + size);
}

std::vector<std::size_t> placed_operand::list_view_positions() const
{
	const auto &layout = m_view.get_descriptor().get_layout();
	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;
	layout.get_extents(extents);
	layout.get_strides(strides);

	std::vector<std::size_t> result;
	if (layout.compute_element_count() != 0)
	{
		list_positions(
			result,
			extents,
			strides,
			0,
			layout.get_offset() -
				m_base.get_descriptor().get_layout().get_offset()
		);
	}

	return result;
}

} // namespace cuda
} // namespace rexlib
