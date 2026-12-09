// SPDX-License-Identifier: GPL-3.0-only

#include "copy_plan.hpp"

#include "../../../dispatch/memory_reach.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/memory_resource.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Scratch is aligned for the widest element, and for the widest word a
/// kernel moves.
constexpr std::size_t scratch_alignment = 16;

kernel_layout make_layout(
	const operand_descriptor &destination,
	const operand_descriptor &source
)
{
	joint_layout_builder builder;
	builder.add_operand(destination.get_layout());
	builder.add_operand(source.get_layout());

	const std::array<std::size_t, 2> element_sizes = {
		get_size(destination.get_data_type()),
		get_size(source.get_data_type())
	};
	return kernel_layout(builder.build(), make_span(element_sizes));
}

bool is_in_host_memory(const operand_descriptor &descriptor) noexcept
{
	const auto *resource = descriptor.get_memory_resource();
	return resource && is_host_accessible(resource->get_kind());
}

} // anonymous namespace

copy_plan::copy_plan(
	const operand_descriptor &destination,
	const operand_descriptor &source
)
	: m_layout(make_layout(destination, source))
	, m_destination_element_size(get_size(destination.get_data_type()))
	, m_source_element_size(get_size(source.get_data_type()))
	, m_strategy(copy_strategy::kernel)
{
	const bool same_type =
		destination.get_data_type() == source.get_data_type();
	const bool destination_host_only =
		is_host_only(destination.get_memory_resource());
	const bool source_host_only =
		is_host_only(source.get_memory_resource());

	if (m_layout.get_element_count() == 0)
	{
		m_strategy = copy_strategy::nothing;
	}
	else if (
		same_type &&
		m_layout.is_dense(0, m_destination_element_size) &&
		m_layout.is_dense(1, m_source_element_size)
	)
	{
		m_strategy = copy_strategy::memory_copy;
	}
	else if (
		same_type &&
		(destination_host_only || source_host_only) &&
		is_in_host_memory(destination) &&
		is_in_host_memory(source)
	)
	{
		m_strategy = copy_strategy::host_copy;
	}
	else
	{
		plan_kernel(destination_host_only, source_host_only);
	}
}

copy_strategy copy_plan::get_strategy() const noexcept
{
	return m_strategy;
}

const kernel_layout& copy_plan::get_layout() const noexcept
{
	return m_layout;
}

std::size_t copy_plan::get_destination_element_size() const noexcept
{
	return m_destination_element_size;
}

std::size_t copy_plan::get_source_element_size() const noexcept
{
	return m_source_element_size;
}

bool copy_plan::stages_source() const noexcept
{
	return m_gather_layout.has_value();
}

bool copy_plan::stages_destination() const noexcept
{
	return m_scatter_layout.has_value();
}

const kernel_layout& copy_plan::get_kernel_layout() const
{
	if (!m_kernel_layout)
	{
		throw std::logic_error(
			"copy_plan::get_kernel_layout: There is no such layout: "
			"the strategy is not kernel."
		);
	}
	return *m_kernel_layout;
}

const kernel_layout& copy_plan::get_gather_layout() const
{
	if (!m_gather_layout)
	{
		throw std::logic_error(
			"copy_plan::get_gather_layout: There is no such layout: "
			"the source is not staged."
		);
	}
	return *m_gather_layout;
}

const kernel_layout& copy_plan::get_scatter_layout() const
{
	if (!m_scatter_layout)
	{
		throw std::logic_error(
			"copy_plan::get_scatter_layout: There is no such layout: "
			"the destination is not staged."
		);
	}
	return *m_scatter_layout;
}

const std::vector<program_scratch_requirement>&
copy_plan::get_scratch_requirements() const noexcept
{
	return m_scratch_requirements;
}

void copy_plan::plan_kernel(
	bool destination_host_only,
	bool source_host_only
)
{
	const auto count = m_layout.get_element_count();
	auto layout = m_layout;

	if (source_host_only)
	{
		m_gather_layout = m_layout.with_dense_operand(0, m_source_element_size);
		layout = layout.with_dense_operand(1, m_source_element_size);
		m_scratch_requirements.emplace_back(
			count * m_source_element_size,
			scratch_alignment,
			memory_resource_affinity::host
		);
	}

	if (destination_host_only)
	{
		m_scatter_layout =
			m_layout.with_dense_operand(1, m_destination_element_size);
		layout = layout.with_dense_operand(0, m_destination_element_size);
		m_scratch_requirements.emplace_back(
			count * m_destination_element_size,
			scratch_alignment,
			memory_resource_affinity::host
		);
	}

	m_kernel_layout = std::move(layout);
}

} // namespace cuda
} // namespace rexlib
