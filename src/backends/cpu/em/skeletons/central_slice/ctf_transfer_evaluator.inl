// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_transfer_evaluator.hpp"

#include <backends/cpu/em/parameters/ctf_optics/contrast_transfer_function_2d_run.hpp> // editorconfig-checker-disable-line

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
ctf_transfer_evaluator<T>::ctf_transfer_evaluator(
	const portable::ctf_phase_coefficients &coefficients,
	const operand_core &ctf_core,
	const slice_disc &disc
)
	: m_sine(resolve_run_function<T>(unary_elementary_function::sin))
	, m_coefficients(coefficients)
	, m_stride(ctf_core.get_stride(0))
	, m_disc(disc)
{
}

template <typename T>
inline
std::size_t ctf_transfer_evaluator<T>::get_image_size() const noexcept
{
	const auto extent = m_disc.get_extent();
	return extent * (extent / 2 + 1);
}

template <typename T>
inline
void ctf_transfer_evaluator<T>::evaluate(const T *ctf, T *image) const noexcept
{
	const portable::contrast_transfer_function_2d<T> function(
		m_coefficients,
		static_cast<double>(ctf[0]),
		static_cast<double>(ctf[m_stride]),
		static_cast<double>(ctf[2 * m_stride]),
		static_cast<double>(ctf[3 * m_stride])
	);

	const auto extent = m_disc.get_extent();
	const auto column_count = extent / 2 + 1;
	for (std::size_t row = 0; row < extent; ++row)
	{
		const auto count = m_disc.get_column_count(row);
		if (count == 0)
		{
			continue;
		}

		evaluate_run_along_x(
			m_sine,
			function,
			T(0),
			static_cast<T>(m_disc.get_frequency(row)),
			static_cast<std::size_t>(count),
			image + row * column_count
		);
	}
}

} // namespace cpu
} // namespace rexlib
