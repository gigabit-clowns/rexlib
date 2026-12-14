// SPDX-License-Identifier: GPL-3.0-only

#include "sample_packed_input.hpp"

#include <rexlib/core/layout/strided_layout.hpp>

#include <atomic>

namespace sample
{

namespace
{

std::atomic<std::size_t>& get_packing_counter() noexcept
{
	static std::atomic<std::size_t> counter(0);
	return counter;
}

} // anonymous namespace

std::size_t sample_packed_input::get_packing_count() noexcept
{
	return get_packing_counter().load();
}

void sample_packed_input::pack(
	const rexlib::operand_descriptor &source,
	const std::int32_t *data
)
{
	++get_packing_counter();

	const auto &layout = source.get_layout();
	std::vector<std::size_t> extents;
	layout.get_extents(extents);
	std::vector<std::ptrdiff_t> strides;
	layout.get_strides(strides);

	const auto count = extents.at(0);
	const auto stride = strides.at(0);
	m_elements.resize(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto index = static_cast<std::ptrdiff_t>(i);
		m_elements[i] = data[layout.get_offset() + index * stride];
	}
}

} // namespace sample
