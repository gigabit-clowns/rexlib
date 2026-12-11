// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace rexlib
{
namespace portable
{

/**
 * @brief Which of its elements an extremum reduction gives, or locates.
 *
 * How two zeros of opposite signs and NaNs rank is for each reducer to say.
 */
enum class extremum
{
	smallest, ///< The smallest element.
	largest ///< The largest element.
};

} // namespace portable
} // namespace rexlib
