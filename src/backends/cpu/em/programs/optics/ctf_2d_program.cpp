// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/optics/ctf_2d_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/em/parameters/ctf_optics/contrast_transfer_function_2d.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/parameters/ctf_optics/ctf_phase_coefficients.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/indices/multidimensional_index.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/skeletons/batched_core/core_map_kernel_factory.hpp>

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
 */
class ctf_2d_kernel
{
public:
	ctf_2d_kernel(
		const ctf_phase_coefficients &coefficients,
		std::size_t extent,
		std::ptrdiff_t parameter_stride
	) noexcept
		: m_coefficients(coefficients)
		, m_extent(extent)
		, m_parameter_stride(parameter_stride)
	{
	}

	template <typename T>
	auto make_map(const std::tuple<const T*> &inputs) const
	{
		const auto *parameters = std::get<0>(inputs);
		const auto at = [this, parameters](std::ptrdiff_t i)
		{
			return static_cast<double>(parameters[i * m_parameter_stride]);
		};
		const contrast_transfer_function_2d<T> ctf(
			m_coefficients,
			at(0),
			at(1),
			at(2),
			at(3)
		);
		const auto extent = static_cast<std::ptrdiff_t>(m_extent);
		const auto first_negative = (extent + 1) / 2;
		return make_elementwise_element_adaptor(
			[ctf, extent, first_negative](
				T *result,
				const multidimensional_index &index
			)
			{
				const auto row = static_cast<std::ptrdiff_t>(index[0]);
				const auto k_y = row < first_negative ? row : row - extent;
				*result = ctf(static_cast<T>(index[1]), static_cast<T>(k_y));
			}
		);
	}

private:
	ctf_phase_coefficients m_coefficients;
	std::size_t m_extent;
	std::ptrdiff_t m_parameter_stride;
};

struct ctf_2d_kernel_factory
{
	template <typename... Outs, typename... Ins>
	ctf_2d_kernel operator()(
		const em::ctf_2d_operation &operation,
		type_list<Outs...>,
		type_list<Ins...>,
		const batched_core_layout_plan &plan
	) const
	{
		const auto extent = operation.get_parameters().get_extent();
		return ctf_2d_kernel(
			ctf_phase_coefficients(
				operation.get_optics(),
				operation.get_pixel_size(),
				extent
			),
			extent,
			plan.get_input_core(0).get_stride(0)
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
