// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_weight.hpp"

#include <backends/cpu/em/parameters/ctf_optics/contrast_transfer_function_2d_run.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
ctf_weight::slice_state<T>::slice_state(
	const parameters_type &parameters,
	const T *ctf,
	const operand_core &ctf_core
) noexcept
	: m_sine(resolve_run_function<T>(unary_elementary_function::sin))
	, m_function(
		parameters,
		static_cast<double>(ctf[0]),
		static_cast<double>(ctf[ctf_core.get_stride(0)]),
		static_cast<double>(ctf[2 * ctf_core.get_stride(0)]),
		static_cast<double>(ctf[3 * ctf_core.get_stride(0)])
	)
{
}

template <typename T>
inline
const portable::contrast_transfer_function_2d<T>&
ctf_weight::slice_state<T>::get_function() const noexcept
{
	return m_function;
}

template <typename T>
inline
unary_run_function<T>
ctf_weight::slice_state<T>::get_sine() const noexcept
{
	return m_sine;
}

inline
ctf_weight::parameters_type ctf_weight::make_parameters(
	const em::insert_ctf_slices_operation &operation,
	std::size_t extent
) noexcept
{
	return em::make_ctf_phase_coefficients(
		operation.get_optics(),
		operation.get_pixel_size(),
		extent
	);
}

template <typename T>
inline
void ctf_weight::fill(
	const slice_state<T> &state,
	std::ptrdiff_t,
	double k_y,
	std::ptrdiff_t k_begin,
	std::size_t count,
	T *numerator_weights,
	T *denominator_weights
) noexcept
{
	evaluate_run_along_x(
		state.get_sine(),
		state.get_function(),
		static_cast<T>(k_begin),
		static_cast<T>(k_y),
		count,
		numerator_weights
	);
	for (std::size_t i = 0; i < count; ++i)
	{
		denominator_weights[i] = numerator_weights[i] * numerator_weights[i];
	}
}

} // namespace cpu
} // namespace rexlib
