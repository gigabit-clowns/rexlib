// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/spectrum/translate_half_spectrum_2d_operation.hpp>

#include "translate_half_spectrum_2d_map_kernel.hpp"

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>
#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_operand_cores.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/skeletons/batched_core/core_map_kernel_factory.hpp>

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/meta/type_list.hpp>

#include <complex>
#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief Makes the map of every image from its shift.
 */
class translate_half_spectrum_2d_kernel
{
public:
	translate_half_spectrum_2d_kernel(
		std::size_t extent,
		std::ptrdiff_t shift_stride
	)
		: m_sincos(
			resolve_run_function<double>(sincos_elementary_function())
		)
		, m_extent(extent)
		, m_shift_stride(shift_stride)
	{
	}

	template <typename T>
	translate_half_spectrum_2d_map_kernel<T> make_map(
		const std::tuple<const std::complex<T>*, const T*> &inputs
	) const
	{
		const auto *shift = std::get<1>(inputs);
		return translate_half_spectrum_2d_map_kernel<T>(
			m_sincos,
			m_extent,
			static_cast<double>(load(shift)),
			static_cast<double>(load(shift + m_shift_stride))
		);
	}

private:
	sincos_run_function<double> m_sincos;
	std::size_t m_extent;
	std::ptrdiff_t m_shift_stride;
};

struct translate_half_spectrum_2d_kernel_factory
{
	template <typename... Outs, typename... Ins>
	translate_half_spectrum_2d_kernel operator()(
		const em::translate_half_spectrum_2d_operation& /*operation*/,
		type_list<Outs...>,
		type_list<Ins...>,
		const batched_core_layout_plan &plan
	) const
	{
		return translate_half_spectrum_2d_kernel(
			get_output_core(plan, 0).get_extent(0),
			get_input_core(plan, 1).get_stride(0)
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	translate_half_spectrum_2d,
	batched_core_program_builder<
		em::translate_half_spectrum_2d_operation,
		core_map_kernel_factory<
			translate_half_spectrum_2d_kernel_factory,
			multidimensional_index_tag
		>,
		rule_always_supported,
		multidimensional_index_tag
	>
);

} // namespace cpu
} // namespace rexlib
