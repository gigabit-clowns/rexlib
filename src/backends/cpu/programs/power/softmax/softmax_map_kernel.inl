// SPDX-License-Identifier: GPL-3.0-only

#include "softmax_map_kernel.hpp"

#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/core/platform/constexpr.hpp>

#include <algorithm>
#include <array>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
softmax_map_kernel<T>::softmax_map_kernel()
	: m_exp(resolve_run_function<T>(unary_elementary_function::exp))
{
}

template <typename T>
template <
	typename Out,
	typename In,
	typename Statistics,
	typename OutStride,
	typename InStride,
	typename StatisticsStride
>
inline
void softmax_map_kernel<T>::operator()(
	const std::tuple<Out*, const In*, const Statistics*> &pointers,
	const std::tuple<OutStride, InStride, StatisticsStride> &strides,
	std::size_t count
) const
{
	// A guess. It is not tuned to any machine.
	REXLIB_CONST_CONSTEXPR std::size_t block_size = 128;

	const auto result = make_strided_pointer_iterator(
		std::get<0>(pointers),
		std::get<0>(strides)
	);
	const auto value = make_strided_pointer_iterator(
		std::get<1>(pointers),
		std::get<1>(strides)
	);
	if (count == 0)
	{
		return;
	}
	const auto statistics = read_statistics(
		std::get<2>(pointers),
		std::get<2>(strides)
	);

	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init)
	std::array<T, block_size> exponentials;
	for (std::size_t begin = 0; begin < count; begin += block_size)
	{
		const auto first = static_cast<std::ptrdiff_t>(begin);
		const auto size = static_cast<std::ptrdiff_t>(
			std::min<std::size_t>(count - begin, block_size)
		);
		for (std::ptrdiff_t i = 0; i < size; ++i)
		{
			exponentials[static_cast<std::size_t>(i)] =
				static_cast<T>(load(&value[first + i])) -
				statistics[first + i].largest;
		}
		m_exp(
			exponentials.data(),
			exponentials.data(),
			static_cast<std::size_t>(size)
		);
		for (std::ptrdiff_t i = 0; i < size; ++i)
		{
			store(
				&result[first + i],
				exponentials[static_cast<std::size_t>(i)] /
					statistics[first + i].divisor
			);
		}
	}
}

template <typename T>
template <typename Statistics>
inline
softmax_map_kernel<T>::block_statistics<Statistics>::block_statistics(
	const Statistics &statistics
) noexcept
	: m_statistics(statistics)
{
}

template <typename T>
template <typename Statistics>
inline
const Statistics&
softmax_map_kernel<T>::block_statistics<Statistics>::operator[](
	std::ptrdiff_t /*index*/
) const noexcept
{
	return m_statistics;
}

template <typename T>
template <typename Statistics, typename Stride>
inline
auto softmax_map_kernel<T>::read_statistics(
	const Statistics *statistics,
	Stride stride
) noexcept
{
	return make_strided_pointer_iterator(statistics, stride);
}

template <typename T>
template <typename Statistics>
inline
typename softmax_map_kernel<T>::template block_statistics<Statistics>
softmax_map_kernel<T>::read_statistics(
	const Statistics *statistics,
	broadcasting_stride_tag /*stride*/
) noexcept
{
	return block_statistics<Statistics>(*statistics);
}

} // namespace cpu
} // namespace rexlib
