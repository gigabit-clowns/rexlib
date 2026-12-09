// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.
//
// How a kernel reads and writes an element and converts between element
// types, as the CPU's numerical/load_store.hpp does: half precision goes
// through single precision, so a double or a 64 bit integer rounds twice on
// its way to half precision, on both backends; a complex value converts
// component by component; a real value into a complex one becomes its real
// part. A floating point value out of the range of the integer it converts
// to is undefined, as in C++.

#include "element_types.hpp"

#include <cuda_fp16.h>

#include <type_traits>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Read an element in the type a kernel computes in.
 *
 * @tparam T The storage type.
 * @param ptr Where the element is.
 * @return compute_type_t<T> Its value.
 */
template <typename T>
__device__ inline T load(const T *ptr) noexcept
{
	return *ptr;
}

__device__ inline float load(const half_bits *ptr) noexcept
{
	return __half2float(__ushort_as_half(ptr->bits));
}

template <typename T>
__device__ inline compute_type_t<complex_bits<T>> load(
	const complex_bits<T> *ptr
) noexcept
{
	return compute_type_t<complex_bits<T>>(load(&ptr->real), load(&ptr->imag));
}

/**
 * @brief Write an element from the type a kernel computes in.
 *
 * @tparam T The storage type.
 * @param ptr Where the element goes.
 * @param value Its value, of the compute type of @p T.
 */
template <typename T>
__device__ inline void store(T *ptr, const T &value) noexcept
{
	*ptr = value;
}

__device__ inline void store(half_bits *ptr, float value) noexcept
{
	ptr->bits = __half_as_ushort(__float2half(value));
}

template <typename T>
__device__ inline void store(
	complex_bits<T> *ptr,
	const compute_type_t<complex_bits<T>> &value
) noexcept
{
	store(&ptr->real, value.real());
	store(&ptr->imag, value.imag());
}

/**
 * @brief Convert a value between compute types.
 *
 * Complex to real has no conversion: neither backend supports it.
 *
 * @tparam To The compute type converted to.
 * @tparam From The compute type converted from.
 * @param value The value.
 * @return To The converted value.
 */
template <typename To, typename From>
__device__ inline To convert(const From &value) noexcept
{
	static_assert(
		!is_device_complex<From>::value || is_device_complex<To>::value,
		"A complex value has no real conversion."
	);

	if constexpr (!is_device_complex<To>::value)
	{
		return static_cast<To>(value);
	}
	else if constexpr (!is_device_complex<From>::value)
	{
		return To(static_cast<typename To::value_type>(value));
	}
	else
	{
		return To(
			static_cast<typename To::value_type>(value.real()),
			static_cast<typename To::value_type>(value.imag())
		);
	}
}

} // namespace cuda
} // namespace rexlib
