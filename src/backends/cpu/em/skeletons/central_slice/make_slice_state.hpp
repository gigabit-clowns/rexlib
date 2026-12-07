// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/slice_insertion_layout_plan.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/span.hpp>

#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Make the state of a slice under a sample weight policy.
 *
 * The state is built from the parameters, a pointer to each state input
 * of the policy placed at the slice and then the core of each of those
 * inputs.
 *
 * @tparam T The real type of the operands.
 * @tparam SampleWeight The sample weight policy. See
 * slice_insertion_functor.
 * @tparam Ins Element types of the inputs.
 * @param parameters The parameters of the sample weights.
 * @param plan The plan of the operands.
 * @param inputs The inputs.
 * @param offsets The offset of each input at the slice.
 * @return The state of the slice.
 */
template <typename T, typename SampleWeight, typename... Ins>
typename SampleWeight::template slice_state<T> make_slice_state(
	const typename SampleWeight::parameters_type &parameters,
	const slice_insertion_layout_plan &plan,
	const std::tuple<const Ins*...> &inputs,
	span<const std::ptrdiff_t> offsets
);

} // namespace cpu
} // namespace rexlib

#include "make_slice_state.inl"
