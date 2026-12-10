// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/creation/arange_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/backends/portable/programs/creation/arange_functor.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

template <typename T>
struct arange_kernel : functor_elementwise_kernel<portable::arange_functor<T>>
{
	using functor_elementwise_kernel<
		portable::arange_functor<T>
	>::functor_elementwise_kernel;
};

struct arange_kernel_factory
{
	template <typename T>
	elementwise_element_adaptor<
		arange_kernel<typename element_compute_type<T>::type>
	> operator()(
		const ops::arange_operation &operation,
		type_list<T> /*output_types*/,
		type_list<> /*input_types*/
	) const
	{
		using compute_type = typename element_compute_type<T>::type;
		return make_elementwise_element_adaptor(
			arange_kernel<compute_type>(
				portable::arange_functor<compute_type>(
					scalar_value_cast<compute_type>(operation.get_start()),
					scalar_value_cast<compute_type>(operation.get_step())
				)
			)
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	arange,
	linear_indexed_elementwise_program_builder<
		ops::arange_operation,
		arange_kernel_factory
	>
);

} // namespace cpu
} // namespace rexlib
