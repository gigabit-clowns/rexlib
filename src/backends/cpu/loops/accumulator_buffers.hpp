// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/meta/type_list.hpp>

#include <cstddef>
#include <memory>
#include <tuple>
#include <utility>

namespace rexlib
{
namespace cpu
{
namespace detail
{

/**
 * @brief One buffer per accumulator type, holding what every thread of a fold
 * split arrived at.
 *
 * Arrays rather than vectors: std::vector<bool> packs its elements into bits,
 * and a reduction over booleans is an ordinary thing to ask for. Two threads
 * writing what look like distinct entries would then be writing the same byte.
 */
// NOLINTBEGIN(cppcoreguidelines-avoid-c-arrays)
template <typename Accumulators>
struct accumulator_buffers;

template <typename... Accumulators>
struct accumulator_buffers<type_list<Accumulators...>>
{
	using type = std::tuple<std::unique_ptr<Accumulators[]>...>;
};

/**
 * @brief Give every buffer the same length.
 *
 * Indexed rather than typed: two accumulators of a kernel may well be of the
 * same type, as the position and the value of an extremum are.
 */
template <typename... Accumulators, std::size_t... As>
void allocate_accumulator_buffers(
	std::tuple<std::unique_ptr<Accumulators[]>...> &buffers,
	std::size_t size,
	std::index_sequence<As...>
);

/**
 * @brief Give every buffer the same length.
 *
 * @tparam Accumulators The accumulator types.
 * @param buffers The buffers.
 * @param size The length, in accumulators. Every one is value-initialized.
 */
template <typename... Accumulators>
void allocate_accumulator_buffers(
	std::tuple<std::unique_ptr<Accumulators[]>...> &buffers,
	std::size_t size
);
// NOLINTEND(cppcoreguidelines-avoid-c-arrays)

} // namespace detail
} // namespace cpu
} // namespace rexlib

#include "accumulator_buffers.inl"
