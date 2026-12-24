// SPDX-License-Identifier: GPL-3.0-only

#include "unit_transfer_table.hpp"

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
unit_transfer_table<T>::unit_transfer_table(std::size_t extent)
	: m_image(extent * (extent / 2 + 1), T(1))
{
}

template <typename T>
inline
const T* unit_transfer_table<T>::get_image() const noexcept
{
	return m_image.data();
}

} // namespace cpu
} // namespace rexlib
