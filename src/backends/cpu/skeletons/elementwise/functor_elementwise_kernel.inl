// SPDX-License-Identifier: GPL-3.0-only

#include "functor_elementwise_kernel.hpp"

#include <backends/cpu/numerical/load_store.hpp>

#include <initializer_list>

namespace rexlib
{
namespace cpu
{

template <typename Functor>
template <typename... Pointers>
inline
void functor_elementwise_kernel<Functor>::operator()(
	Pointers... pointers
) const noexcept
{
	run(std::tuple<>(), pointers...);
}

template <typename Functor>
template <typename... Outputs, typename Next, typename... Rest>
inline
typename std::enable_if<!std::is_const<Next>::value>::type
functor_elementwise_kernel<Functor>::run(
	const std::tuple<Outputs*...> &outputs,
	Next *next,
	Rest... rest
) const noexcept
{
	run(std::tuple_cat(outputs, std::make_tuple(next)), rest...);
}

template <typename Functor>
template <typename... Outputs, typename... Inputs>
inline
void functor_elementwise_kernel<Functor>::run(
	const std::tuple<Outputs*...> &outputs,
	const Inputs*... inputs
) const noexcept
{
	store_outputs(
		outputs,
		m_functor(load(inputs)...),
		std::index_sequence_for<Outputs...>()
	);
}

template <typename Functor>
template <typename Outputs, typename Result>
inline
void functor_elementwise_kernel<Functor>::store_outputs(
	const Outputs &outputs,
	const Result &result,
	std::index_sequence<0>
) noexcept
{
	store(std::get<0>(outputs), result);
}

template <typename Functor>
template <typename Outputs, typename Result, std::size_t... Is>
inline
void functor_elementwise_kernel<Functor>::store_outputs(
	const Outputs &outputs,
	const Result &result,
	std::index_sequence<Is...>
) noexcept
{
	(void) std::initializer_list<int> {
		(store(std::get<Is>(outputs), std::get<Is>(result)), 0)...
	};
}

} // namespace cpu
} // namespace rexlib
