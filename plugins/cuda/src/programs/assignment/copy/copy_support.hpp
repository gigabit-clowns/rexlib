// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <type_traits>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Whether a copy converts a source type to a destination type: the
 * CPU's predicate, so that both backends copy the same pairs.
 *
 * Over the library's element types: a source converts where the C++ type
 * converts implicitly. Seen by the builder and by the launch table, which
 * has a launcher exactly for these pairs.
 *
 * @tparam T The element type of the destination.
 * @tparam Q The element type of the source.
 */
template <typename T, typename Q>
struct copy_support : std::is_convertible<Q, T> {};

} // namespace cuda
} // namespace rexlib
