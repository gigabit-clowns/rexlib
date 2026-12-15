// SPDX-License-Identifier: GPL-3.0-only

#include "make_slice_state.hpp"

#include "slice_insertion_operand_cores.hpp"

#include <utility>

namespace rexlib
{
namespace cpu
{
namespace detail
{

template <typename T, typename SampleWeight, typename... Ins, std::size_t... Is>
inline
typename SampleWeight::template slice_state<T> make_slice_state(
	const typename SampleWeight::parameters_type &parameters,
	const slice_insertion_layout_plan &plan,
	const std::tuple<const Ins*...> &inputs,
	span<const std::ptrdiff_t> offsets,
	std::index_sequence<Is...>
)
{
	// Unused when the state of a slice reads no input.
	(void) plan;
	(void) inputs;
	(void) offsets;

	return typename SampleWeight::template slice_state<T>(
		parameters,
		(std::get<Is>(inputs) + offsets[Is])...,
		get_input_core(plan, Is)...
	);
}

} // namespace detail

template <typename T, typename SampleWeight, typename... Ins>
inline
typename SampleWeight::template slice_state<T> make_slice_state(
	const typename SampleWeight::parameters_type &parameters,
	const slice_insertion_layout_plan &plan,
	const std::tuple<const Ins*...> &inputs,
	span<const std::ptrdiff_t> offsets
)
{
	return detail::make_slice_state<T, SampleWeight>(
		parameters,
		plan,
		inputs,
		offsets,
		typename SampleWeight::state_input_indices_type()
	);
}

} // namespace cpu
} // namespace rexlib
