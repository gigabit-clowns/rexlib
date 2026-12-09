// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

/// The largest elements, sixteen bytes aligned as their eight byte halves.
struct double_word
{
	std::uint64_t parts[2];
};

/**
 * @brief The type an element of a size is moved as, whatever it holds.
 *
 * Aligned as the elements of that size are: by their size up to eight
 * bytes, and by eight beyond.
 *
 * @tparam Size The size of the element: 1, 2, 4, 8 or 16 bytes.
 */
template <std::size_t Size>
struct element_word;

template <>
struct element_word<1> { using type = std::uint8_t; };
template <>
struct element_word<2> { using type = std::uint16_t; };
template <>
struct element_word<4> { using type = std::uint32_t; };
template <>
struct element_word<8> { using type = std::uint64_t; };
template <>
struct element_word<16> { using type = double_word; };

template <std::size_t Size>
using element_word_t = typename element_word<Size>::type;

} // namespace cuda
} // namespace rexlib
