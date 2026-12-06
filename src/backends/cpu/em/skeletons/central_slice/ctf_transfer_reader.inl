// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_transfer_reader.hpp"

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
ctf_transfer_reader<T>::ctf_transfer_reader(
	const ctf_transfer_table<T> &table
)
	: m_table(&table)
	, m_image(
		table.holds_images() ? 0 : table.get_evaluator().get_image_size()
	)
	, m_holds_image(false)
	, m_index(0)
{
}

template <typename T>
inline
const T* ctf_transfer_reader<T>::read(const T *ctf, std::size_t index)
{
	if (m_table->holds_images())
	{
		return m_table->get_image(index);
	}

	if (!m_holds_image || m_index != index)
	{
		m_table->get_evaluator().evaluate(ctf, m_image.data());
		m_holds_image = true;
		m_index = index;
	}
	return m_image.data();
}

} // namespace cpu
} // namespace rexlib
