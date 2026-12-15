// SPDX-License-Identifier: GPL-3.0-only

#include "sample_packed_input.hpp"

namespace sample
{

template <typename Reader>
inline
void sample_packed_input::read(
	const rexlib::operand_descriptor &source,
	const std::int32_t *data,
	const Reader &reader
)
{
	const std::lock_guard<std::mutex> lock(m_mutex);

	if (!source.has_contents_of(m_source))
	{
		// Nothing is held while the elements are packed, so that a failure
		// leaves nothing standing for an input it no longer matches.
		m_source = rexlib::operand_descriptor();
		pack(source, data);
		m_source = source;
	}

	reader(m_elements);
}

} // namespace sample
