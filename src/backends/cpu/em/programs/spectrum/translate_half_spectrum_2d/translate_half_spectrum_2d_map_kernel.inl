// SPDX-License-Identifier: GPL-3.0-only

#include "translate_half_spectrum_2d_map_kernel.hpp"

#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>
#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/skeletons/fourier/axis_phase.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
translate_half_spectrum_2d_map_kernel<T>::
translate_half_spectrum_2d_map_kernel(
	sincos_run_function<double> sincos,
	std::size_t extent,
	double shift_x,
	double shift_y
)
	: m_y_factors(extent)
	, m_x_factors(extent / 2 + 1)
{
	fill_axis_phase(
		sincos,
		m_y_factors.data(),
		m_y_factors.size(),
		extent,
		-shift_y
	);
	fill_axis_phase(
		sincos,
		m_x_factors.data(),
		m_x_factors.size(),
		extent,
		-shift_x
	);
	if (extent % 2 == 0)
	{
		// The row n / 2 holds the frequency -n / 2, and not n / 2.
		auto &nyquist = m_y_factors[extent / 2];
		nyquist = std::conj(nyquist);
	}
}

template <typename T>
template <typename OutputStride, typename InputStride>
inline
void translate_half_spectrum_2d_map_kernel<T>::operator()(
	const std::tuple<std::complex<T>*, const std::complex<T>*> &pointers,
	const std::tuple<OutputStride, InputStride> &strides,
	std::size_t count,
	const multidimensional_index &index
) const noexcept
{
	const auto results = make_strided_pointer_iterator(
		std::get<0>(pointers),
		std::get<0>(strides)
	);
	const auto spectrum = make_strided_pointer_iterator(
		std::get<1>(pointers),
		std::get<1>(strides)
	);

	if (index.get_inner_axis() == 1)
	{
		const auto y = m_y_factors[index[0]];
		const auto *x = m_x_factors.data() + index[1];
		for (std::size_t i = 0; i < count; ++i)
		{
			const auto position = static_cast<std::ptrdiff_t>(i);
			const auto factor = multiply(y, x[i]);
			const auto value = load(&spectrum[position]);
			store(&results[position], multiply(value, factor));
		}
		return;
	}

	const auto *y = m_y_factors.data() + index[0];
	const auto x = m_x_factors[index[1]];
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto position = static_cast<std::ptrdiff_t>(i);
		const auto factor = multiply(y[i], x);
		const auto value = load(&spectrum[position]);
		store(&results[position], multiply(value, factor));
	}
}

template <typename T>
inline
std::complex<T> translate_half_spectrum_2d_map_kernel<T>::multiply(
	const std::complex<T> &x,
	const std::complex<T> &y
) noexcept
{
	return std::complex<T>(
		x.real() * y.real() - x.imag() * y.imag(),
		x.real() * y.imag() + x.imag() * y.real()
	);
}

} // namespace cpu
} // namespace rexlib
