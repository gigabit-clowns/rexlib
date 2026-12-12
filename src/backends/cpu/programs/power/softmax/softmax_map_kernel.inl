// SPDX-License-Identifier: GPL-3.0-only

#include "softmax_map_kernel.hpp"

#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/backends/portable/programs/power/softmax_map_functor.hpp>

namespace rexlib
{
namespace cpu
{

template <
	typename Out,
	typename In,
	typename Statistics,
	typename OutStride,
	typename InStride,
	typename StatisticsStride
>
inline
void softmax_map_kernel::operator()(
	const std::tuple<Out*, const In*, const Statistics*> &pointers,
	const std::tuple<OutStride, InStride, StatisticsStride> &strides,
	std::size_t count
) const noexcept
{
	using compute_type = typename element_compute_type<In>::type;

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
	const portable::softmax_map_functor softmax;

	for (std::size_t i = 0; i < count; ++i)
	{
		const auto n = static_cast<std::ptrdiff_t>(i);
		const auto element = static_cast<compute_type>(load(&value[n]));
		store(&result[n], softmax(element, statistics[n]));
	}
}

template <typename Statistics>
inline
softmax_map_kernel::block_statistics<Statistics>::block_statistics(
	const Statistics &statistics
) noexcept
	: m_statistics(statistics)
{
}

template <typename Statistics>
inline
const Statistics &softmax_map_kernel::block_statistics<Statistics>::operator[](
	std::ptrdiff_t /*index*/
) const noexcept
{
	return m_statistics;
}

template <typename Statistics, typename Stride>
inline
auto softmax_map_kernel::read_statistics(
	const Statistics *statistics,
	Stride stride
) noexcept
{
	return make_strided_pointer_iterator(statistics, stride);
}

template <typename Statistics>
inline
softmax_map_kernel::block_statistics<Statistics>
softmax_map_kernel::read_statistics(
	const Statistics *statistics,
	broadcasting_stride_tag /*stride*/
) noexcept
{
	return block_statistics<Statistics>(*statistics);
}

} // namespace cpu
} // namespace rexlib
