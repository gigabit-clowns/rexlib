// SPDX-License-Identifier: GPL-3.0-only

#include "fourier_program.hpp"

#include "fourier_passes.hpp"

#include "../../config.hpp"
#include "../../hardware/caching_allocator/cuda_buffer.hpp"
#include "../../hardware/launch_context.hpp"

#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>

#include <cstddef>
#include <utility>

namespace rexlib
{
namespace cuda
{

template <typename Fft>
inline
fourier_program<Fft>::fourier_program(
	fourier_plan plan,
	std::optional<Fft> fft,
	ops::fourier_direction direction,
	double scale,
	copy_launcher copy_in,
	copy_launcher copy,
	fourier_scale_launcher scale_launcher
)
	: m_plan(std::move(plan))
	, m_fft(std::move(fft))
	, m_direction(direction)
	, m_scale(scale)
	, m_copy_in(copy_in)
	, m_copy(copy)
	, m_scale_launcher(scale_launcher)
	, m_has_work_area(false)
{
	// cuFFT asks for a work area aligned to the element; the coalescing
	// alignment is a multiple of it.
	const std::size_t alignment = REXLIB_CUDA_COALESCE_ALIGN_BYTES;
	if (m_fft && m_fft->get_work_size() != 0)
	{
		m_scratch_requirements.emplace_back(
			m_fft->get_work_size(),
			alignment,
			memory_resource_affinity::device
		);
		m_has_work_area = true;
	}
	if (m_plan.get_scratch_size() != 0)
	{
		m_scratch_requirements.emplace_back(
			m_plan.get_scratch_size(),
			alignment,
			memory_resource_affinity::device
		);
	}
}

template <typename Fft>
inline
span<const program_scratch_requirement>
fourier_program<Fft>::get_scratch_requirements() const
{
	return make_span(m_scratch_requirements);
}

template <typename Fft>
inline
void fourier_program<Fft>::launch(
	span<const std::shared_ptr<buffer>> output_operands,
	span<const std::shared_ptr<const buffer>> input_operands,
	span<const std::shared_ptr<buffer>> scratch_operands,
	const launch_context &context
) const
{
	auto *const output = static_cast<char*>(
		cuda_buffer::cast(*output_operands[0]).get_device_ptr()
	);
	const auto *const input = static_cast<const char*>(
		cuda_buffer::cast(*input_operands[0]).get_device_ptr()
	);
	void *const work_area = m_has_work_area
		? cuda_buffer::cast(*scratch_operands[0]).get_device_ptr()
		: nullptr;
	auto *const staging = m_plan.get_scratch_size() != 0
		? static_cast<char*>(
			cuda_buffer::cast(
				*scratch_operands[m_has_work_area ? 1 : 0]
			).get_device_ptr()
		)
		: nullptr;
	const auto writable = [&](fourier_buffer which) -> char*
	{
		return which == fourier_buffer::output ? output : staging;
	};

	const bool scale_in = m_plan.is_copy_in_scaled() && m_scale != 1.0;
	if (const auto *const copy_in = m_plan.get_copy_in())
	{
		if (scale_in)
		{
			run_fourier_scale(
				m_scale_launcher,
				*copy_in,
				writable(m_plan.get_copy_in_destination()),
				input,
				m_scale,
				context
			);
		}
		else
		{
			run_fourier_copy(
				m_copy_in,
				*copy_in,
				writable(m_plan.get_copy_in_destination()),
				input,
				context
			);
		}
	}

	// The adaptor is there exactly when the plan has a transform.
	if (!m_fft)
	{
		return;
	}

	const auto source_buffer = m_plan.get_transform_source();
	const char *const source = source_buffer == fourier_buffer::input
		? input
		: writable(source_buffer);
	char *const destination = writable(m_plan.get_transform_destination());
	for (std::size_t launch = 0; launch < m_plan.get_launch_count(); ++launch)
	{
		m_fft->transform(
			m_direction,
			destination + m_plan.get_destination_offset(launch),
			source + m_plan.get_source_offset(launch),
			work_area,
			context.get_stream()
		);
	}

	const bool scale_out = !m_plan.is_copy_in_scaled() && m_scale != 1.0;
	if (const auto *const copy_out = m_plan.get_copy_out())
	{
		if (!scale_out)
		{
			run_fourier_copy(
				m_copy,
				*copy_out,
				output,
				staging,
				context
			);
		}
		else
		{
			run_fourier_scale(
				m_scale_launcher,
				*copy_out,
				output,
				staging,
				m_scale,
				context
			);
		}
	}
	else if (scale_out)
	{
		run_fourier_scale(
			m_scale_launcher,
			m_plan.get_output_layout(),
			output,
			output,
			m_scale,
			context
		);
	}
}

} // namespace cuda
} // namespace rexlib
