// SPDX-License-Identifier: GPL-3.0-only

// A0 spike, E6. The one operation with two type pivots: a converting copy,
// destination type by source type. Equal types are erased to the element
// size (five kernels). A complex source converts only to a complex
// destination.

#include "portable/portable.hpp"
#include "elementwise_kernels.hpp"

#include <type_traits>

namespace rexlib
{
namespace cuda
{
namespace spike
{

template <typename T>
struct compute_type
{
	using type = T;
};

template <>
struct compute_type<half_bits>
{
	using type = float;
};

template <>
struct compute_type<complex_half_bits>
{
	using type = device_complex<float>;
};

template <typename T>
struct is_device_complex : std::false_type {};

template <typename T>
struct is_device_complex<device_complex<T>> : std::true_type {};

// Converts between compute types, as the CPU's cast does between storage
// types.
template <typename To>
struct convert_functor
{
	template <typename From, typename Target = To>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<
		!is_device_complex<Target>::value,
		Target
	>::type
	operator()(From value) const noexcept
	{
		return static_cast<Target>(value);
	}

	template <typename From, typename Target = To>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<
		is_device_complex<Target>::value && !is_device_complex<From>::value,
		Target
	>::type
	operator()(From value) const noexcept
	{
		return Target(static_cast<typename Target::value_type>(value));
	}

	template <typename From, typename Target = To>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<
		is_device_complex<Target>::value && is_device_complex<From>::value,
		Target
	>::type
	operator()(From value) const noexcept
	{
		return Target(
			static_cast<typename Target::value_type>(value.real()),
			static_cast<typename Target::value_type>(value.imag())
		);
	}
};

template <std::size_t Size>
struct bytes
{
	unsigned char values[Size];
};

struct identity_functor
{
	template <typename T>
	REXLIB_PORTABLE_FUNCTION T operator()(T value) const noexcept
	{
		return value;
	}
};

// Equal types.
template <typename To, typename From>
constexpr
typename std::enable_if<
	std::is_same<To, From>::value,
	elementwise_launcher
>::type
copy_entry() noexcept
{
	return &launch_elementwise<
		identity_functor, bytes<sizeof(To)>, bytes<sizeof(To)>
	>;
}

// A complex source into a real destination: no entry.
template <typename To, typename From>
constexpr
typename std::enable_if<
	!std::is_same<To, From>::value &&
	is_device_complex<typename compute_type<From>::type>::value &&
	!is_device_complex<typename compute_type<To>::type>::value,
	elementwise_launcher
>::type
copy_entry() noexcept
{
	return nullptr;
}

template <typename To, typename From>
constexpr
typename std::enable_if<
	!std::is_same<To, From>::value &&
	!(
		is_device_complex<typename compute_type<From>::type>::value &&
		!is_device_complex<typename compute_type<To>::type>::value
	),
	elementwise_launcher
>::type
copy_entry() noexcept
{
	return &launch_elementwise<
		convert_functor<typename compute_type<To>::type>, To, From
	>;
}

#define ROW_ENTRY(From) copy_entry<ROW_TO, From>(),
#define ROW(To) { REXLIB_CUDA_SPIKE_TYPES(ROW_ENTRY) },

extern const elementwise_launcher copy_launch_table[16][16];
const elementwise_launcher copy_launch_table[16][16] = {
#define ROW_TO bool
	ROW(bool)
#undef ROW_TO
#define ROW_TO char
	ROW(char)
#undef ROW_TO
#define ROW_TO std::int8_t
	ROW(std::int8_t)
#undef ROW_TO
#define ROW_TO std::uint8_t
	ROW(std::uint8_t)
#undef ROW_TO
#define ROW_TO std::int16_t
	ROW(std::int16_t)
#undef ROW_TO
#define ROW_TO std::uint16_t
	ROW(std::uint16_t)
#undef ROW_TO
#define ROW_TO std::int32_t
	ROW(std::int32_t)
#undef ROW_TO
#define ROW_TO std::uint32_t
	ROW(std::uint32_t)
#undef ROW_TO
#define ROW_TO std::int64_t
	ROW(std::int64_t)
#undef ROW_TO
#define ROW_TO std::uint64_t
	ROW(std::uint64_t)
#undef ROW_TO
#define ROW_TO half_bits
	ROW(half_bits)
#undef ROW_TO
#define ROW_TO float
	ROW(float)
#undef ROW_TO
#define ROW_TO double
	ROW(double)
#undef ROW_TO
#define ROW_TO complex_half_bits
	ROW(complex_half_bits)
#undef ROW_TO
#define ROW_TO device_complex<float>
	ROW(device_complex<float>)
#undef ROW_TO
#define ROW_TO device_complex<double>
	ROW(device_complex<double>)
#undef ROW_TO
};

} // namespace spike
} // namespace cuda
} // namespace rexlib
