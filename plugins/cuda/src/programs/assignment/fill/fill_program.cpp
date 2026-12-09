// SPDX-License-Identifier: GPL-3.0-only

#include "fill_launch_table.hpp"

#include "../../../dispatch/cuda_program_builder.hpp"
#include "../../../dispatch/program_builder_registration_macros.hpp"
#include "../../../hardware/caching_allocator/cuda_buffer.hpp"
#include "../../../hardware/launch_context.hpp"
#include "../../../hardware/stream_program.hpp"
#include "../../../loops/kernel_layout.hpp"
#include "../../../loops/launch_geometry.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/ops/assignment/fill_operation.hpp>

#include <array>
#include <cstring>
#include <memory>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

/**
 * @brief Get the launcher of a fill of elements of a size.
 *
 * @param element_size Size of the elements: 1, 2, 4, 8 or 16 bytes.
 * @return fill_launcher The launcher.
 */
fill_launcher get_fill_launcher(std::size_t element_size) noexcept
{
	std::size_t index = 0;
	while ((std::size_t(1) << index) < element_size)
	{
		++index;
	}

	return fill_launchers[index];
}

/**
 * @brief Writes one value to every element of its output.
 */
class fill_program final
	: public stream_program
{
public:
	fill_program(
		kernel_layout layout,
		fill_launcher launcher,
		const fill_value &value
	)
		: m_layout(std::move(layout))
		, m_launcher(launcher)
		, m_value(value)
	{
	}

	void launch(
		span<const std::shared_ptr<buffer>> output_operands,
		span<const std::shared_ptr<const buffer>> /*input_operands*/,
		span<const std::shared_ptr<buffer>> /*scratch_operands*/,
		const launch_context &context
	) const override
	{
		auto *data = cuda_buffer::cast(*output_operands[0]).get_device_ptr();
		const auto geometry = make_launch_geometry(
			m_layout.get_kernel_element_count(),
			context.get_profile()
		);

		const auto launch_count = m_layout.get_launch_count();
		for (std::size_t launch = 0; launch < launch_count; ++launch)
		{
			m_launcher(
				context.get_stream(),
				geometry,
				m_layout.make_flat_layout<1>(launch),
				data,
				m_value
			);
		}
	}

private:
	kernel_layout m_layout;
	fill_launcher m_launcher;
	fill_value m_value;
};

/**
 * @brief Builds the programs of @ref ops::fill_operation.
 *
 * The value is turned into the bytes of the element on the host, which are
 * those the device reads for every element type, so the program only picks
 * its kernel by the size of the element.
 */
class fill_program_builder final
	: public rule_program_builder<
		fill_program_builder,
		cuda_program_builder,
		ops::fill_operation
	>
{
public:
	kernel_layout make_plan(
		const ops::fill_operation& /*operation*/,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> /*input_descriptors*/
	) const
	{
		const auto &destination = output_descriptors[0];
		joint_layout_builder builder;
		builder.add_operand(destination.get_layout());

		const std::array<std::size_t, 1> element_sizes = {
			get_size(destination.get_data_type())
		};
		return kernel_layout(builder.build(), make_span(element_sizes));
	}

	template <typename T>
	std::shared_ptr<program> make_program(
		const ops::fill_operation &operation,
		kernel_layout &layout,
		type_list<T> /*output_element_types*/,
		type_list<> /*input_element_types*/,
		command_queue& /*queue*/,
		program_cache* /*cache*/
	) const
	{
		static_assert(sizeof(T) <= sizeof(fill_value), "Too large a type.");

		const auto element = scalar_value_cast<T>(operation.get_fill_value());
		fill_value value = {};
		std::memcpy(value.data(), &element, sizeof(T));

		return std::make_shared<fill_program>(
			std::move(layout),
			get_fill_launcher(sizeof(T)),
			value
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(fill, fill_program_builder);

} // namespace cuda
} // namespace rexlib
