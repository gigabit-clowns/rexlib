// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief A cyclic shift along one axis.
 *
 * The shift is how many elements the output's first index along the axis
 * is offset from the input's, e.g. `output[0] == input[shift]` along that
 * axis alone. It always lies in `(0, extent)`: a shift of zero is the
 * identity and has no reason to appear here.
 */
class roll_axis_shift
{
public:
	roll_axis_shift(std::size_t axis, std::size_t shift) noexcept;

	std::size_t get_axis() const noexcept;
	std::size_t get_shift() const noexcept;

private:
	std::size_t m_axis;
	std::size_t m_shift;
};

} // namespace cpu
} // namespace rexlib
