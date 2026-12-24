// SPDX-License-Identifier: GPL-3.0-only

#include "run_function_elementwise_kernel.hpp"

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>

#include <rexlib/core/platform/constexpr.hpp>

#include <algorithm>
#include <array>
#include <initializer_list>
#include <type_traits>

namespace rexlib
{
namespace cpu
{

namespace detail
{

/// Whether a run function takes an operand where it lies.
template <typename Stride>
using is_contiguous_stride = std::is_same<Stride, contiguous_stride_tag>;

/// Get an operand where it lies.
template <typename T, typename Stride, typename Buffer>
inline
T* stage_operand(
	T *operand,
	Stride /*stride*/,
	Buffer& /*buffer*/,
	std::size_t /*count*/,
	std::true_type /*is_contiguous*/
) noexcept
{
	return operand;
}

/// Gather an input into its buffer.
template <typename T, typename Stride, typename Buffer>
inline
const T* stage_operand(
	const T *input,
	Stride stride,
	Buffer &buffer,
	std::size_t count,
	std::false_type /*is_contiguous*/
) noexcept
{
	const std::ptrdiff_t step = stride;
	for (std::size_t i = 0; i < count; ++i)
	{
		buffer[i] = input[static_cast<std::ptrdiff_t>(i) * step];
	}
	return buffer.data();
}

/// Get the buffer of an output.
template <typename T, typename Stride, typename Buffer>
inline
typename std::enable_if<!std::is_const<T>::value, T*>::type
stage_operand(
	T* /*output*/,
	Stride /*stride*/,
	Buffer &buffer,
	std::size_t /*count*/,
	std::false_type /*is_contiguous*/
) noexcept
{
	return buffer.data();
}

/// Leave an operand that was used where it lies.
template <typename T, typename Stride, typename Buffer>
inline
void unstage_operand(
	T* /*operand*/,
	Stride /*stride*/,
	const Buffer& /*buffer*/,
	std::size_t /*count*/,
	std::true_type /*is_contiguous*/
) noexcept
{
}

/// Leave an input.
template <typename T, typename Stride, typename Buffer>
inline
void unstage_operand(
	const T* /*input*/,
	Stride /*stride*/,
	const Buffer& /*buffer*/,
	std::size_t /*count*/,
	std::false_type /*is_contiguous*/
) noexcept
{
}

/// Scatter an output from its buffer.
template <typename T, typename Stride, typename Buffer>
inline
typename std::enable_if<!std::is_const<T>::value>::type
unstage_operand(
	T *output,
	Stride stride,
	const Buffer &buffer,
	std::size_t count,
	std::false_type /*is_contiguous*/
) noexcept
{
	const std::ptrdiff_t step = stride;
	for (std::size_t i = 0; i < count; ++i)
	{
		output[static_cast<std::ptrdiff_t>(i) * step] = buffer[i];
	}
}

} // namespace detail

template <typename Function>
inline
run_function_elementwise_kernel<Function>::run_function_elementwise_kernel(
	Function function
) noexcept
	: m_function(std::move(function))
{
}

template <typename Function>
template <typename T, typename... Pointers, typename... Strides>
inline
void run_function_elementwise_kernel<Function>::operator()(
	const std::tuple<T*, Pointers...> &pointers,
	const std::tuple<Strides...> &strides,
	std::size_t count
) const
{
	static_assert(
		1 + sizeof...(Pointers) == sizeof...(Strides),
		"Pointer count and stride count must match."
	);

	run(pointers, strides, count, std::index_sequence_for<Strides...>());
}

template <typename Function>
template <
	typename T,
	typename... Pointers,
	typename... Strides,
	std::size_t... Is
>
inline
void run_function_elementwise_kernel<Function>::run(
	const std::tuple<T*, Pointers...> &pointers,
	const std::tuple<Strides...> &strides,
	std::size_t count,
	std::index_sequence<Is...>
) const
{
	// A guess. It is not tuned to any machine.
	REXLIB_CONST_CONSTEXPR std::size_t block_size = 256;

	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init)
	std::array<std::array<T, block_size>, sizeof...(Strides)> buffers;
	for (std::size_t begin = 0; begin < count; begin += block_size)
	{
		const auto size = std::min<std::size_t>(count - begin, block_size);
		const auto first = static_cast<std::ptrdiff_t>(begin);
		const auto block = std::make_tuple(
			(
				std::get<Is>(pointers) +
				first * static_cast<std::ptrdiff_t>(std::get<Is>(strides))
			)...
		);

		m_function(
			detail::stage_operand(
				std::get<Is>(block),
				std::get<Is>(strides),
				buffers[Is],
				size,
				typename detail::is_contiguous_stride<Strides>::type()
			)...,
			size
		);
		(void) std::initializer_list<int> {
			(
				detail::unstage_operand(
					std::get<Is>(block),
					std::get<Is>(strides),
					buffers[Is],
					size,
					typename detail::is_contiguous_stride<Strides>::type()
				),
				0
			)...
		};
	}
}

} // namespace cpu
} // namespace rexlib
