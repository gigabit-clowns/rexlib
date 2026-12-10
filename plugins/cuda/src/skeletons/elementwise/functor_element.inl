// SPDX-License-Identifier: GPL-3.0-only

#include "functor_element.hpp"

#include "../../numerical/load_store.hpp"

#include <tuple>

namespace rexlib
{
namespace cuda
{

template <typename Functor, typename... Outs, typename... Ins>
inline
functor_element<Functor, type_list<Outs...>, type_list<Ins...>>
::functor_element(
	const std::array<void*, sizeof...(Outs)> &outputs,
	const std::array<const void*, sizeof...(Ins)> &inputs
) noexcept
	: m_outputs()
	, m_inputs()
{
	for (std::size_t i = 0; i < sizeof...(Outs); ++i)
	{
		m_outputs[i] = static_cast<char*>(outputs[i]);
	}
	for (std::size_t i = 0; i < sizeof...(Ins); ++i)
	{
		m_inputs[i] = static_cast<const char*>(inputs[i]);
	}
}

template <typename Functor, typename... Outs, typename... Ins>
__device__ inline
void
functor_element<Functor, type_list<Outs...>, type_list<Ins...>>
::operator()(const offsets_type &offsets) const noexcept
{
	compute(
		offsets,
		std::index_sequence_for<Outs...>(),
		std::index_sequence_for<Ins...>()
	);
}

template <typename Functor, typename... Outs, typename... Ins>
template <std::size_t... OutputIndices, std::size_t... InputIndices>
__device__ inline
void
functor_element<Functor, type_list<Outs...>, type_list<Ins...>>::compute(
	const offsets_type &offsets,
	std::index_sequence<OutputIndices...> output_indices,
	std::index_sequence<InputIndices...> /*input_indices*/
) const noexcept
{
	store_outputs(
		offsets,
		Functor()(
			load(
				reinterpret_cast<const Ins*>(
					m_inputs[InputIndices] +
					offsets[sizeof...(Outs) + InputIndices]
				)
			)...
		),
		output_indices
	);
}

template <typename Functor, typename... Outs, typename... Ins>
template <typename Result>
__device__ inline
void
functor_element<Functor, type_list<Outs...>, type_list<Ins...>>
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

template <typename Functor, typename... Outs, typename... Ins>
template <typename Result, std::size_t... OutputIndices>
__device__ inline
void
functor_element<Functor, type_list<Outs...>, type_list<Ins...>>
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
