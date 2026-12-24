// SPDX-License-Identifier: GPL-3.0-only

#include "elementary_kernel_factory.hpp"

namespace rexlib
{
namespace cpu
{

template <typename Function, typename Kernel>
template <typename T>
inline
auto elementary_kernel_factory<Function, Kernel>::make_kernel(
	std::true_type /*is_evaluated_in_vectors*/
)
{
	const auto function = resolve_run_function<T>(Function());
	return run_function_elementwise_kernel<
		typename std::remove_const<decltype(function)>::type
	>(function);
}

template <typename Function, typename Kernel>
template <typename T>
inline
Kernel elementary_kernel_factory<Function, Kernel>::make_kernel(
	std::false_type /*is_evaluated_in_vectors*/
)
{
	return Kernel();
}

template <typename Function, typename Kernel>
template <typename Op, typename T, typename... Outs, typename... Ins>
inline
auto elementary_kernel_factory<Function, Kernel>::operator()(
	const Op& /*operation*/,
	type_list<T, Outs...> /*output_types*/,
	type_list<Ins...> /*input_types*/
) const
{
	return make_kernel<T>(
		std::integral_constant<
			bool,
			std::is_same<T, float>::value || std::is_same<T, double>::value
		>()
	);
}

} // namespace cpu
} // namespace rexlib
