// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/optics/ctf_2d_operation.hpp>

#include "ctf_2d_map_kernel.hpp"

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>
#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_operand_cores.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/skeletons/batched_core/core_map_kernel_factory.hpp>

#include <rexlib/backends/portable/em/parameters/ctf_optics/contrast_transfer_function_2d.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/meta/type_list.hpp>

#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief Makes the CTF of every image from its parameters.
 *
 * @tparam T The real type of the CTF.
 */
template <typename T>
class ctf_2d_kernel
{
public:
	ctf_2d_kernel(
		const portable::ctf_phase_coefficients &coefficients,
		std::size_t extent,
		std::ptrdiff_t parameter_stride
	)
		: m_sine(resolve_run_function<T>(unary_elementary_function::sin))
		, m_coefficients(coefficients)
		, m_extent(extent)
		, m_parameter_stride(parameter_stride)
	{
	}

	ctf_2d_map_kernel<T> make_map(const std::tuple<const T*> &inputs) const
	{
		const auto *parameters = std::get<0>(inputs);
		const auto at = [this, parameters](std::ptrdiff_t i)
		{
			return static_cast<double>(
				load(parameters + i * m_parameter_stride)
			);
		};
		const portable::contrast_transfer_function_2d<T> ctf(
			m_coefficients,
			at(0),
			at(1),
			at(2),
			at(3)
		);
		return ctf_2d_map_kernel<T>(m_sine, ctf, m_extent);
	}

private:
	unary_run_function<T> m_sine;
	portable::ctf_phase_coefficients m_coefficients;
	std::size_t m_extent;
	std::ptrdiff_t m_parameter_stride;
};

struct ctf_2d_kernel_factory
{
	template <typename T>
	ctf_2d_kernel<T> operator()(
		const em::ctf_2d_operation &operation,
		type_list<T>,
		type_list<T>,
		const batched_core_layout_plan &plan
	) const
	{
		const auto extent = operation.get_parameters().get_extent();
		return ctf_2d_kernel<T>(
			em::make_ctf_phase_coefficients(
				operation.get_optics(),
				operation.get_pixel_size(),
				extent
			),
			extent,
			get_input_core(plan, 0).get_stride(0)
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	ctf_2d,
	batched_core_program_builder<
		em::ctf_2d_operation,
		core_map_kernel_factory<
			ctf_2d_kernel_factory,
			multidimensional_index_tag
		>,
		rule_always_supported,
		multidimensional_index_tag
	>
);

} // namespace cpu
} // namespace rexlib
