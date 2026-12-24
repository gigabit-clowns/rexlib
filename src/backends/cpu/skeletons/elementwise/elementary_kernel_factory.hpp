// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "run_function_elementwise_kernel.hpp"

#include <rexlib/core/meta/type_list.hpp>

#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <type_traits>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Kernel factory of an elementwise operation that computes an
 * elementary function.
 *
 * Over float and double elements the kernel evaluates the function in vector
 * form, with the @ref run_function_elementwise_kernel of what
 * @ref resolve_run_function gives for it when the factory is invoked. Over
 * any other type it is the kernel given.
 *
 * @tparam Function The function: a type @ref resolve_run_function takes a
 * value of, as @ref sincos_elementary_function or a
 * `std::integral_constant` of a @ref unary_elementary_function.
 * @tparam Kernel The run kernel of the other element types,
 * value-initialized.
 */
template <typename Function, typename Kernel>
class elementary_kernel_factory
{
public:
	/**
	 * @brief Create the kernel.
	 *
	 * @param operation The operation the program is built for. Unused.
	 * @param output_types type_list of the output element types. Every
	 * operand is of the same type.
	 * @param input_types type_list of the input element types. Unused.
	 * @return The kernel.
	 */
	template <typename Op, typename T, typename... Outs, typename... Ins>
	auto operator()(
		const Op &operation,
		type_list<T, Outs...> output_types,
		type_list<Ins...> input_types
	) const;

private:
	template <typename T>
	static auto make_kernel(std::true_type is_evaluated_in_vectors);

	template <typename T>
	static Kernel make_kernel(std::false_type is_evaluated_in_vectors);
};

} // namespace cpu
} // namespace rexlib

#include "elementary_kernel_factory.inl"
