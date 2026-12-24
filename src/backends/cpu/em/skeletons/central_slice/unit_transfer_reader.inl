// SPDX-License-Identifier: GPL-3.0-only

#include "unit_transfer_reader.hpp"

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
unit_transfer_reader<T>::unit_transfer_reader(
	const unit_transfer_table<T> &table
) noexcept
	: m_table(&table)
{
}

template <typename T>
inline
const T* unit_transfer_reader<T>::read() const noexcept
{
	return m_table->get_image();
}

} // namespace cpu
} // namespace rexlib
