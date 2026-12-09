// SPDX-License-Identifier: GPL-3.0-only

#include "copy_launch_table.hpp"
#include "copy_plan.hpp"
#include "copy_support.hpp"
#include "cuda_transfer_program_builder.hpp"

#include "../../../dispatch/program_builder_registration_macros.hpp"
#include "../../../hardware/caching_allocator/cuda_buffer.hpp"
#include "../../../hardware/error.hpp"
#include "../../../hardware/host_step.hpp"
#include "../../../hardware/launch_context.hpp"
#include "../../../hardware/stream_program.hpp"
#include "../../../loops/host_copy.hpp"
#include "../../../loops/launch_geometry.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/ops/assignment/copy_operation.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

/**
 * @brief Where the device reaches a buffer: this backend's buffers through
 * their device pointer, any other through the host's.
 */
const void* get_reachable_data(const buffer &buf) noexcept
{
	const auto *own = dynamic_cast<const cuda_buffer*>(&buf);
	return own ? own->get_device_ptr() : buf.get_host_ptr();
}

void* get_reachable_data(buffer &buf) noexcept
{
	auto *own = dynamic_cast<cuda_buffer*>(&buf);
	return own ? own->get_device_ptr() : buf.get_host_ptr();
}

/**
 * @brief A copy on the host, as a host step.
 *
 * It holds raw pointers. Those into this backend's memory stay valid while
 * the command runs, since the buffers record it as a use. Those into any
 * other memory stay valid because the queue finishes a command holding a
 * buffer it did not allocate before its submit returns: see
 * @ref cuda_command_queue.
 */
class host_copy_work final
	: public host_work
{
public:
	host_copy_work(
		kernel_layout layout,
		std::size_t element_size,
		void *destination,
		const void *source
	)
		: m_layout(std::move(layout))
		, m_element_size(element_size)
		, m_destination(destination)
		, m_source(source)
	{
	}

	void run() noexcept override
	{
		copy_on_host(m_layout, m_element_size, m_destination, m_source);
	}

private:
	kernel_layout m_layout;
	std::size_t m_element_size;
	void *m_destination;
	const void *m_source;
};

void enqueue_host_copy(
	cudaStream_t stream,
	const kernel_layout &layout,
	std::size_t element_size,
	void *destination,
	const void *source
)
{
	enqueue_host_step(
		stream,
		std::make_unique<host_copy_work>(
			layout,
			element_size,
			destination,
			source
		)
	);
}

/**
 * @brief Copies its input into its output, converting the elements, in
 * whichever memory either is.
 */
class copy_program final
	: public stream_program
{
public:
	copy_program(copy_plan plan, copy_launcher launcher)
		: m_plan(std::move(plan))
		, m_launcher(launcher)
	{
	}

	span<const program_scratch_requirement>
	get_scratch_requirements() const override
	{
		return make_span(m_plan.get_scratch_requirements());
	}

	void launch(
		span<const std::shared_ptr<buffer>> output_operands,
		span<const std::shared_ptr<const buffer>> input_operands,
		span<const std::shared_ptr<buffer>> scratch_operands,
		const launch_context &context
	) const override
	{
		auto &destination = *output_operands[0];
		const auto &source = *input_operands[0];

		switch (m_plan.get_strategy())
		{
		case copy_strategy::nothing:
			break;
		case copy_strategy::memory_copy:
			copy_memory(destination, source, context);
			break;
		case copy_strategy::host_copy:
			enqueue_host_copy(
				context.get_stream(),
				m_plan.get_layout(),
				m_plan.get_source_element_size(),
				destination.get_host_ptr(),
				source.get_host_ptr()
			);
			break;
		case copy_strategy::kernel:
			copy_through_kernel(
				destination,
				source,
				scratch_operands,
				context
			);
			break;
		}
	}

private:
	copy_plan m_plan;
	copy_launcher m_launcher;

	void copy_memory(
		buffer &destination,
		const buffer &source,
		const launch_context &context
	) const
	{
		const auto &layout = m_plan.get_layout();
		auto *destination_data = static_cast<unsigned char*>(
			get_reachable_data(destination)
		) + layout.compute_offset(0, 0);
		const auto *source_data = static_cast<const unsigned char*>(
			get_reachable_data(source)
		) + layout.compute_offset(1, 0);

		// A destination that is its own source is already what it should
		// be, and the driver is not asked to copy memory onto itself.
		if (destination_data == source_data)
		{
			return;
		}

		const auto size =
			layout.get_element_count() * m_plan.get_source_element_size();
		REXLIB_CUDA_CHECK(
			cudaMemcpyAsync(
				destination_data,
				source_data,
				size,
				cudaMemcpyDefault,
				context.get_stream()
			)
		);
	}

	void copy_through_kernel(
		buffer &destination,
		const buffer &source,
		span<const std::shared_ptr<buffer>> scratch_operands,
		const launch_context &context
	) const
	{
		auto *const stream = context.get_stream();
		std::size_t scratch = 0;

		const void *kernel_source = nullptr;
		if (const auto *gather = m_plan.get_gather_layout())
		{
			auto &staged = cuda_buffer::cast(*scratch_operands[scratch++]);
			enqueue_host_copy(
				stream,
				*gather,
				m_plan.get_source_element_size(),
				staged.get_host_ptr(),
				source.get_host_ptr()
			);
			kernel_source = staged.get_device_ptr();
		}
		else
		{
			kernel_source = get_reachable_data(source);
		}

		const auto *scatter = m_plan.get_scatter_layout();
		cuda_buffer *staged_destination = nullptr;
		void *kernel_destination = nullptr;
		if (scatter)
		{
			staged_destination =
				&cuda_buffer::cast(*scratch_operands[scratch++]);
			kernel_destination = staged_destination->get_device_ptr();
		}
		else
		{
			kernel_destination = get_reachable_data(destination);
		}

		const auto &layout = *m_plan.get_kernel_layout();
		const auto geometry = make_launch_geometry(
			layout.get_kernel_element_count(),
			context.get_profile()
		);
		const auto launch_count = layout.get_launch_count();
		for (std::size_t launch = 0; launch < launch_count; ++launch)
		{
			m_launcher(
				stream,
				geometry,
				layout.make_flat_layout<2>(launch),
				kernel_destination,
				kernel_source
			);
		}

		if (scatter)
		{
			enqueue_host_copy(
				stream,
				*scatter,
				m_plan.get_destination_element_size(),
				destination.get_host_ptr(),
				staged_destination->get_host_ptr()
			);
		}
	}
};

/**
 * @brief Builds the programs of @ref ops::copy_operation.
 */
class copy_program_builder final
	: public rule_program_builder<
		copy_program_builder,
		cuda_transfer_program_builder,
		ops::copy_operation,
		copy_support
	>
{
public:
	copy_plan make_plan(
		const ops::copy_operation& /*operation*/,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const
	{
		return copy_plan(output_descriptors[0], input_descriptors[0]);
	}

	template <typename T, typename Q>
	std::shared_ptr<program> make_program(
		const ops::copy_operation& /*operation*/,
		copy_plan &plan,
		type_list<T> /*output_element_types*/,
		type_list<Q> /*input_element_types*/,
		command_queue& /*queue*/,
		program_cache* /*cache*/
	) const
	{
		const auto to = static_cast<std::size_t>(numerical_type_of<T>::value);
		const auto from =
			static_cast<std::size_t>(numerical_type_of<Q>::value);

		return std::make_shared<copy_program>(
			std::move(plan),
			copy_launchers[to][from]
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(copy, copy_program_builder);

} // namespace cuda
} // namespace rexlib
