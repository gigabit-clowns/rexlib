// SPDX-License-Identifier: GPL-3.0-only

#include "sample_copy_program.hpp"

#include "sample_packed_input.hpp"

#include <cstdint>
#include <utility>
#include <vector>

namespace sample
{

sample_copy_program::sample_copy_program(
	std::shared_ptr<sample_packed_input> packed,
	rexlib::operand_descriptor source,
	std::size_t count,
	std::ptrdiff_t offset,
	std::ptrdiff_t stride
) noexcept
	: m_packed(std::move(packed))
	, m_source(std::move(source))
	, m_count(count)
	, m_offset(offset)
	, m_stride(stride)
{
}

void sample_copy_program::execute(
	rexlib::span<const std::shared_ptr<rexlib::buffer>> outputs,
	rexlib::span<const std::shared_ptr<const rexlib::buffer>> inputs,
	rexlib::span<const rexlib::content_stamp> input_stamps,
	rexlib::span<const std::shared_ptr<rexlib::buffer>> /*scratch*/
) const
{
	// The source as it is in this launch: the layout the program was built
	// for, holding what the command says it holds.
	auto launched_source = m_source;
	launched_source.set_content_stamp(input_stamps[0]);

	const auto *source =
		static_cast<const std::int32_t*>(inputs[0]->get_host_ptr());
	auto *destination =
		static_cast<std::int32_t*>(outputs[0]->get_host_ptr());
	const auto count = m_count;
	const auto offset = m_offset;
	const auto stride = m_stride;

	m_packed->read(
		launched_source,
		source,
		[destination, count, offset, stride] (
			const std::vector<std::int32_t> &elements
		)
		{
			for (std::size_t i = 0; i < count; ++i)
			{
				const auto index = static_cast<std::ptrdiff_t>(i);
				destination[offset + index * stride] = elements[i];
			}
		}
	);
}

} // namespace sample
