// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cuda/std/complex>
#include <cuda/version>

#include <cstdint>
#include <type_traits>

#if CCCL_VERSION < 3005000
#	error "The CUDA plugin needs the complex functions of CCCL 3.5.0 or later"
#endif

namespace rexlib
{
namespace cuda
{

/**
 * @brief The complex type a kernel computes in.
 *
 * Inside rexlib::cuda the name cuda is this namespace, so CCCL's has to be
 * written ::cuda.
 *
 * @tparam T The type of each component.
 */
template <typename T>
using device_complex = ::cuda::std::complex<T>;

/**
 * @brief A half precision value as a kernel sees it in memory: its bits.
 *
 * The library's float16_t cannot be used in a kernel, since its members are
 * defined in the library, so a kernel reads and writes the 16 bits instead.
 */
struct half_bits
{
	std::uint16_t bits;
};

/**
 * @brief A complex value as a kernel sees it in memory: its two components,
 * as std::complex lays them out.
 *
 * Kept apart from @ref device_complex, which may ask for a wider alignment
 * than the host's std::complex guarantees.
 *
 * @tparam T How each component is stored.
 */
template <typename T>
struct complex_bits
{
	T real;
	T imag;
};

/**
 * @brief The type a kernel sees in memory for an element type.
 *
 * @tparam Type The element type.
 */
template <numerical_type Type>
struct storage_type;

template <>
struct storage_type<numerical_type::boolean> { using type = bool; };
template <>
struct storage_type<numerical_type::char8> { using type = char; };
template <>
struct storage_type<numerical_type::int8> { using type = std::int8_t; };
template <>
struct storage_type<numerical_type::uint8> { using type = std::uint8_t; };
template <>
struct storage_type<numerical_type::int16> { using type = std::int16_t; };
template <>
struct storage_type<numerical_type::uint16> { using type = std::uint16_t; };
template <>
struct storage_type<numerical_type::int32> { using type = std::int32_t; };
template <>
struct storage_type<numerical_type::uint32> { using type = std::uint32_t; };
template <>
struct storage_type<numerical_type::int64> { using type = std::int64_t; };
template <>
struct storage_type<numerical_type::uint64> { using type = std::uint64_t; };
template <>
struct storage_type<numerical_type::float16> { using type = half_bits; };
template <>
struct storage_type<numerical_type::float32> { using type = float; };
template <>
struct storage_type<numerical_type::float64> { using type = double; };
template <>
struct storage_type<numerical_type::complex_float16>
{
	using type = complex_bits<half_bits>;
};
template <>
struct storage_type<numerical_type::complex_float32>
{
	using type = complex_bits<float>;
};
template <>
struct storage_type<numerical_type::complex_float64>
{
	using type = complex_bits<double>;
};

template <numerical_type Type>
using storage_type_t = typename storage_type<Type>::type;

/**
 * @brief The type a kernel computes in for a storage type: the type itself,
 * except that half precision computes in single precision and a complex
 * value in @ref device_complex.
 *
 * @tparam Storage The storage type.
 */
template <typename Storage>
struct compute_type
{
	using type = Storage;
};

template <>
struct compute_type<half_bits>
{
	using type = float;
};

template <typename T>
struct compute_type<complex_bits<T>>
{
	using type = device_complex<typename compute_type<T>::type>;
};

template <typename Storage>
using compute_type_t = typename compute_type<Storage>::type;

/**
 * @brief Tell whether a compute type is complex.
 *
 * @tparam T The compute type.
 */
template <typename T>
struct is_device_complex : std::false_type {};

template <typename T>
struct is_device_complex<device_complex<T>> : std::true_type {};

} // namespace cuda
} // namespace rexlib
