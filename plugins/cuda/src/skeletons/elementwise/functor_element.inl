// SPDX-License-Identifier: GPL-3.0-only

#include "functor_element.hpp"

#include "../../numerical/load_store.hpp"

#include <algorithm>
#include <tuple>

namespace rexlib
{
namespace cuda
{

template <
	typename Functor,
	typename... Outs,
	typename... Ins,
	std::size_t Indices
>
inline
functor_element<Functor, type_list<Outs...>, type_list<Ins...>, Indices>
::functor_element(
	const std::array<void*, sizeof...(Outs)> &outputs,
	const std::array<const void*, sizeof...(Ins)> &inputs,
	const Functor &functor
) noexcept
	: m_outputs()
	, m_inputs()
	, m_functor(functor)
{
	std::transform(
		outputs.cbegin(),
		outputs.cend(),
		m_outputs.begin(),
		[] (void *output) { return static_cast<char*>(output); }
	);
	std::transform(
		inputs.cbegin(),
		inputs.cend(),
		m_inputs.begin(),
		[] (const void *input) { return static_cast<const char*>(input); }
	);
}

template <
	typename Functor,
	typename... Outs,
	typename... Ins,
	std::size_t Indices
>
__device__ inline
void
functor_element<Functor, type_list<Outs...>, type_list<Ins...>, Indices>
::operator()(const offsets_type &offsets) const noexcept
{
	compute(
		offsets,
		std::index_sequence_for<Outs...>(),
		std::index_sequence_for<Ins...>(),
		std::make_index_sequence<Indices>()
	);
}

template <
	typename Functor,
	typename... Outs,
	typename... Ins,
	std::size_t Indices
>
template <
	std::size_t... OutputIndices,
	std::size_t... InputIndices,
	std::size_t... IndexIndices
>
__device__ inline
void
functor_element<Functor, type_list<Outs...>, type_list<Ins...>, Indices>
::compute(
	const offsets_type &offsets,
	std::index_sequence<OutputIndices...> output_indices,
	std::index_sequence<InputIndices...> /*input_indices*/,
	std::index_sequence<IndexIndices...> /*index_indices*/
) const noexcept
{
	store_outputs(
		offsets,
		m_functor(
			load(
				reinterpret_cast<const Ins*>(
					m_inputs[InputIndices] +
					offsets[sizeof...(Outs) + InputIndices]
				)
			)...,
			static_cast<std::size_t>(
				offsets[sizeof...(Outs) + sizeof...(Ins) + IndexIndices]
			)...
		),
		output_indices
	);
}

template <
	typename Functor,
	typename... Outs,
	typename... Ins,
	std::size_t Indices
>
template <typename Result>
__device__ inline
void
functor_element<Functor, type_list<Outs...>, type_list<Ins...>, Indices>
::store_outputs(
	const offsets_type &offsets,
	const Result &result,
	std::index_sequence<0> /*output_indices*/
) const noexcept
{
	using output_type =
		typename type_list_element<0, type_list<Outs...>>::type;

	store(reinterpret_cast<output_type*>(m_outputs[0] + offsets[0]), result);
}

template <
	typename Functor,
	typename... Outs,
	typename... Ins,
	std::size_t Indices
>
template <typename Result, std::size_t... OutputIndices>
__device__ inline
void
functor_element<Functor, type_list<Outs...>, type_list<Ins...>, Indices>
::store_outputs(
	const offsets_type &offsets,
	const Result &result,
	std::index_sequence<OutputIndices...> /*output_indices*/
) const noexcept
{
	(
		store(
			reinterpret_cast<Outs*>(
				m_outputs[OutputIndices] + offsets[OutputIndices]
			),
			std::get<OutputIndices>(result)
		),
		...
	);
}

} // namespace cuda
} // namespace rexlib
