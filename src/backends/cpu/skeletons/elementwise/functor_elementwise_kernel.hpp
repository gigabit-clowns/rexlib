// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/platform/attributes.hpp>

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Element kernel built from a portable functor.
 *
 * A functor is the function of an operation for one element: it takes the
 * value of each input and returns the value of the output, or a pair or a
 * tuple with the value of each output in the order the operation declares
 * them. This kernel gives it the storage: it loads every input, invokes the
 * functor and stores what it returns. Every input is loaded before any
 * output is stored, so an output may be one of the inputs.
 *
 * The values are loaded and stored as @ref load and @ref store do, so the
 * functor computes in the compute type of each element.
 *
 * A program derives its kernel from this one in its anonymous namespace.
 * The loops instantiated over a type local to a file are that file's own,
 * so a compiler inlines each into its only caller whatever its size, which
 * it does not do for a kernel that every file shares.
 *
 * @tparam Functor The functor, invoked with one value per input. Must be
 * default constructible.
 *
 * @see elementwise_element_adaptor
 */
template <typename Functor>
class functor_elementwise_kernel
{
public:
	/**
	 * @brief Compute one element.
	 *
	 * @tparam Pointers The pointer of each operand, outputs first. An
	 * output is a pointer to a non-const element and an input a pointer to
	 * a const one.
	 * @param pointers The pointer to the element of each operand.
	 */
	template <typename... Pointers>
	void operator()(Pointers... pointers) const noexcept;

private:
	/**
	 * @brief Set the next output apart from the pointers left to sort.
	 */
	template <typename... Outputs, typename Next, typename... Rest>
	typename std::enable_if<!std::is_const<Next>::value>::type
	run(
		const std::tuple<Outputs*...> &outputs,
		Next *next,
		Rest... rest
	) const noexcept;

	/**
	 * @brief Compute the element once only inputs are left to sort.
	 */
	template <typename... Outputs, typename... Inputs>
	void run(
		const std::tuple<Outputs*...> &outputs,
		const Inputs*... inputs
	) const noexcept;

	/**
	 * @brief Store the value of a single output.
	 */
	template <typename Outputs, typename Result>
	static void store_outputs(
		const Outputs &outputs,
		const Result &result,
		std::index_sequence<0> output_indices
	) noexcept;

	/**
	 * @brief Store the value of each of several outputs, in their order.
	 */
	template <typename Outputs, typename Result, std::size_t... Is>
	static void store_outputs(
		const Outputs &outputs,
		const Result &result,
		std::index_sequence<Is...> output_indices
	) noexcept;

	REXLIB_NO_UNIQUE_ADDRESS Functor m_functor;
};

} // namespace cpu
} // namespace rexlib

#include "functor_elementwise_kernel.inl"
