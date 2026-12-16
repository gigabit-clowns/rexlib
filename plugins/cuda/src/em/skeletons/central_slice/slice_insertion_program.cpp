// SPDX-License-Identifier: GPL-3.0-only

#include "slice_insertion_program.hpp"

#include "../../../config.hpp"
#include "../../../hardware/caching_allocator/cuda_buffer.hpp"
#include "../../../hardware/device_table.hpp"
#include "../../../hardware/event.hpp"
#include "../../../hardware/launch_context.hpp"
#include "../../../logger.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>

#include <algorithm>
#include <exception>
#include <utility>

namespace rexlib
{
namespace cuda
{

slice_insertion_program::slice_insertion_program(
	const slice_insertion_operands &operands,
	const slice_insertion_window &window,
	std::vector<unsigned char> parameters,
	slice_insertion_prepare_launcher prepare,
	slice_insertion_gather_launcher gather,
	std::vector<std::shared_ptr<const device_table>> tables,
	std::int64_t kept_count,
	std::int64_t run_size,
	std::size_t real_size,
	std::size_t geometry_size
)
	: m_operands(operands)
	, m_window(window)
	, m_parameters(std::move(parameters))
	, m_prepare(prepare)
	, m_gather(gather)
	, m_tables(std::move(tables))
	, m_kept_count(kept_count)
	, m_run_size(run_size)
{
	const auto scratch = make_slice_insertion_scratch(
		m_operands.slice_extent,
		m_kept_count * m_run_size,
		static_cast<std::int64_t>(real_size),
		static_cast<std::int64_t>(geometry_size)
	);
	if (scratch.size != 0)
	{
		m_scratch_requirements.emplace_back(
			static_cast<std::size_t>(scratch.size),
			REXLIB_CUDA_COALESCE_ALIGN_BYTES,
			memory_resource_affinity::device
		);
	}
}

span<const program_scratch_requirement>
slice_insertion_program::get_scratch_requirements() const
{
	return make_span(m_scratch_requirements);
}

void slice_insertion_program::launch(
	span<const std::shared_ptr<buffer>> output_operands,
	span<const std::shared_ptr<const buffer>> input_operands,
	span<const std::shared_ptr<buffer>> scratch_operands,
	const launch_context &context
) const
{
	if (m_kept_count == 0)
	{
		return;
	}

	auto operands = m_operands;
	for (std::size_t input = 0; input < input_operands.size(); ++input)
	{
		operands.inputs[input] = static_cast<const char*>(
			cuda_buffer::cast(*input_operands[input]).get_device_ptr()
		);
	}
	for (std::size_t output = 0; output < 2; ++output)
	{
		operands.outputs[output] = static_cast<char*>(
			cuda_buffer::cast(*output_operands[output]).get_device_ptr()
		);
	}
	operands.offsets =
		static_cast<const std::int64_t*>(m_tables.front()->get_data());
	char *scratch = m_scratch_requirements.empty()
		? nullptr
		: static_cast<char*>(
			cuda_buffer::cast(*scratch_operands[0]).get_device_ptr()
		);

	std::vector<std::unique_ptr<event>> uses;
	for (const auto &table : m_tables)
	{
		uses.push_back(table->reserve_use());
	}
	const auto stream = context.get_stream();
	const auto record_uses = [this, &uses, stream]
	{
		for (std::size_t i = 0; i < m_tables.size(); ++i)
		{
			m_tables[i]->record_use(stream, std::move(uses[i]));
		}
	};

	try
	{
		const auto slice_count = operands.slice_count;
		std::int64_t first = 0;
		do
		{
			const auto count = std::min(m_run_size, slice_count - first);
			const slice_insertion_run run{
				scratch, 0, m_kept_count, first, count
			};
			m_prepare(
				stream,
				context.get_profile(),
				operands,
				run,
				m_window,
				m_parameters.data()
			);
			m_gather(
				stream,
				context.get_profile(),
				operands,
				run,
				m_window,
				first == 0
			);
			first += count;
		}
		while (first < slice_count);
	}
	catch (...)
	{
		// The launches issued before the failure read the tables too.
		try
		{
			record_uses();
		}
		catch (const std::exception &exception)
		{
			REXLIB_CUDA_LOG_ERROR(
				"slice_insertion_program: The reads of a failed launch could "
				"not be recorded: {}",
				exception.what()
			);
		}
		throw;
	}
	record_uses();
}

} // namespace cuda
} // namespace rexlib
