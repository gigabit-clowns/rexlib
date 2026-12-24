// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "exponential_sum_run_kernel.hpp"

#include <rexlib/core/meta/type_list.hpp>

#include <backends/cpu/numerical/load_store.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Kernel factory returning the @ref exponential_sum_run_kernel of an
 * element kernel for the type its input is computed in.
 *
 * @tparam Kernel The element kernel, value-initialized.
 */
template <typename Kernel>
class exponential_sum_kernel_factory
{
public:
	/**
	 * @brief Create the kernel.
	 *
	 * @param operation The operation the program is built for. Unused.
	 * @param output_types type_list of the output element types. Unused.
	 * @param input_types type_list of the input element type.
	 * @return The kernel.
	 */
	template <typename Op, typename... Outs, typename In>
	exponential_sum_run_kernel<Kernel, typename element_compute_type<In>::type>
	operator()(
		const Op &operation,
		type_list<Outs...> output_types,
		type_list<In> input_types
	) const;
};

} // namespace cpu
} // namespace rexlib

#include "exponential_sum_kernel_factory.inl"
