// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include <rexlib/core/meta/type_list.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Computes one element of an elementwise program with a portable
 * functor.
 *
 * A functor is the function of an operation for one element. This gives it
 * the storage: from where the element of each operand is, it loads every
 * input, invokes the functor and stores what it returns. Every input is
 * loaded before any output is stored, so an output may be one of the inputs.
 *
 * The values are loaded and stored as @ref load and @ref store do, so the
 * functor computes in the compute type of each element.
 *
 * @tparam Functor The functor, invoked with one value per input. It returns
 * the value of the output, or a pair or a tuple with the value of each
 * output, in order. Default constructible.
 * @tparam Outputs type_list of the storage type of each output.
 * @tparam Inputs type_list of the storage type of each input.
 */
template <typename Functor, typename Outputs, typename Inputs>
class functor_element;

template <typename Functor, typename... Outs, typename... Ins>
class functor_element<Functor, type_list<Outs...>, type_list<Ins...>>
{
public:
	/// The offset in bytes of the element of every operand, outputs first.
	using offsets_type =
		std::array<std::int64_t, sizeof...(Outs) + sizeof...(Ins)>;

	/**
	 * @brief Construct from the buffers of the operands.
	 *
	 * @param outputs The start of the buffer of each output.
	 * @param inputs The start of the buffer of each input.
	 */
	functor_element(
		const std::array<void*, sizeof...(Outs)> &outputs,
		const std::array<const void*, sizeof...(Ins)> &inputs
	) noexcept;

	/**
	 * @brief Compute one element.
	 *
	 * @param offsets Where the element of each operand is, in bytes from
	 * the start of its buffer.
	 */
	__device__ void operator()(const offsets_type &offsets) const noexcept;

private:
	std::array<char*, sizeof...(Outs)> m_outputs;
	std::array<const char*, sizeof...(Ins)> m_inputs;

	/**
	 * @brief Load the inputs, invoke the functor and store its result.
	 */
	template <std::size_t... OutputIndices, std::size_t... InputIndices>
	__device__ void compute(
		const offsets_type &offsets,
		std::index_sequence<OutputIndices...> output_indices,
		std::index_sequence<InputIndices...> input_indices
	) const noexcept;

	/**
	 * @brief Store the value of a single output.
	 */
	template <typename Result>
	__device__ void store_outputs(
		const offsets_type &offsets,
		const Result &result,
		std::index_sequence<0> output_indices
	) const noexcept;

	/**
	 * @brief Store the value of each of several outputs, in their order.
	 */
	template <typename Result, std::size_t... OutputIndices>
	__device__ void store_outputs(
		const offsets_type &offsets,
		const Result &result,
		std::index_sequence<OutputIndices...> output_indices
	) const noexcept;
};

} // namespace cuda
} // namespace rexlib

#include "functor_element.inl"
