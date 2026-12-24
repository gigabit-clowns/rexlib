// SPDX-License-Identifier: GPL-3.0-only

#include "exponential_sum_kernel_factory.hpp"

namespace rexlib
{
namespace cpu
{

template <typename Kernel>
template <typename Op, typename... Outs, typename In>
inline
exponential_sum_run_kernel<Kernel, typename element_compute_type<In>::type>
exponential_sum_kernel_factory<Kernel>::operator()(
	const Op& /*operation*/,
	type_list<Outs...> /*output_types*/,
	type_list<In> /*input_types*/
) const
{
	return {};
}

} // namespace cpu
} // namespace rexlib
