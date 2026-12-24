// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/spectrum/half_spectrum_radial_count_3d_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_radial_count_3d_functor.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/meta/type_list.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

template <typename T>
struct half_spectrum_radial_count_3d_kernel
	: functor_elementwise_kernel<
		portable::half_spectrum_radial_count_3d_functor<T>
	>
{
	using functor_elementwise_kernel<
		portable::half_spectrum_radial_count_3d_functor<T>
	>::functor_elementwise_kernel;
};

struct half_spectrum_radial_count_3d_kernel_factory
{
	template <typename T>
	elementwise_element_adaptor<half_spectrum_radial_count_3d_kernel<T>>
	operator()(
		const em::half_spectrum_radial_count_3d_operation &operation,
		type_list<T> /*output_types*/,
		type_list<> /*input_types*/
	) const
	{
		return make_elementwise_element_adaptor(
			half_spectrum_radial_count_3d_kernel<T>(
				portable::half_spectrum_radial_count_3d_functor<T>(
					operation.get_parameters().get_extent()
				)
			)
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	half_spectrum_radial_count_3d,
	linear_indexed_elementwise_program_builder<
		em::half_spectrum_radial_count_3d_operation,
		half_spectrum_radial_count_3d_kernel_factory
	>
);

} // namespace cpu
} // namespace rexlib
