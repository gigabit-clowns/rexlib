// SPDX-License-Identifier: GPL-3.0-only

#include "slice_match_chunk.hpp"

#include <rexlib/core/platform/assert.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
void slice_match_chunk<T>::weigh(
	const complex_type *slice,
	const complex_type *image,
	const T *transfer,
	const T *weights,
	std::size_t count
) noexcept
{
	REXLIB_ASSERT(count <= size);

	for (std::size_t column = 0; column < count; ++column)
	{
		const auto slice_real = slice[column].real();
		const auto slice_imaginary = slice[column].imag();
		const auto image_real = image[column].real();
		const auto image_imaginary = image[column].imag();
		const auto weight = weights[column] * transfer[column];
		m_real[column] = weight * (
			slice_real * image_real + slice_imaginary * image_imaginary
		);
		m_imaginary[column] = weight * (
			slice_real * image_imaginary - slice_imaginary * image_real
		);
		m_powers[column] = weight * transfer[column] * (
			slice_real * slice_real + slice_imaginary * slice_imaginary
		);
	}
}

template <typename T>
inline
const typename slice_match_chunk<T>::value_array_type&
slice_match_chunk<T>::get_real() const noexcept
{
	return m_real;
}

template <typename T>
inline
const typename slice_match_chunk<T>::value_array_type&
slice_match_chunk<T>::get_imaginary() const noexcept
{
	return m_imaginary;
}

template <typename T>
inline
const typename slice_match_chunk<T>::value_array_type&
slice_match_chunk<T>::get_powers() const noexcept
{
	return m_powers;
}

} // namespace cpu
} // namespace rexlib
