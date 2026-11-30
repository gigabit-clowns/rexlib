// SPDX-License-Identifier: GPL-3.0-only

#include "boolean_cast.hpp"

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
bool boolean_cast(const T &value) noexcept
{
	return value != T(0);
}

} // namespace cpu
} // namespace rexlib
