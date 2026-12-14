// SPDX-License-Identifier: GPL-3.0-only

#include "translate_half_spectrum_2d_map_kernel.hpp"

#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_translation.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/spectrum/signed_frequency.hpp> // editorconfig-checker-disable-line

#include <cstdint>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
translate_half_spectrum_2d_map_kernel<T>::
translate_half_spectrum_2d_map_kernel(
	std::size_t extent,
	double shift_x,
	double shift_y
)
	: m_y_factors(extent)
	, m_x_factors(extent / 2 + 1)
{
	// The factors are computed in double precision whatever T is.
	const portable::half_spectrum_translation<std::complex<double>>
		translation(extent, shift_x, shift_y);
	const auto to_factor = [] (const std::complex<double> &factor)
	{
		return std::complex<T>(
			static_cast<T>(factor.real()),
			static_cast<T>(factor.imag())
		);
	};
	const auto n = static_cast<std::int32_t>(extent);
	for (std::int32_t i = 0; i < n; ++i)
	{
		m_y_factors[static_cast<std::size_t>(i)] =
			to_factor(translation(0, portable::signed_frequency(i, n)));
	}
	for (std::int32_t j = 0; j <= n / 2; ++j)
	{
		m_x_factors[static_cast<std::size_t>(j)] = to_factor(translation(j, 0));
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
