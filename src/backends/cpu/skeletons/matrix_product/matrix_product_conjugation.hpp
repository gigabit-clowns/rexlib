// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace rexlib
{
namespace cpu
{

/**
 * @brief Which operand of a matrix product is conjugated before it.
 */
enum class matrix_product_conjugation
{
	none,
	left
};

} // namespace cpu
} // namespace rexlib
