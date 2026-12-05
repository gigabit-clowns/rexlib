// SPDX-License-Identifier: GPL-3.0-only

#include "softmax_map_kernel.hpp"

#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <cmath>

namespace rexlib
{
namespace cpu
{

inline
softmax_map_kernel::softmax_map_kernel(
	double largest,
	double divisor
) noexcept
	: m_largest(largest)
	, m_divisor(divisor)
{
}

template <typename Out, typename In, typename OutStride, typename InStride>
inline
void softmax_map_kernel::operator()(
	const std::tuple<Out*, const In*> &pointers,
	const std::tuple<OutStride, InStride> &strides,
	std::size_t count
) const noexcept
{
	using compute_type = typename element_compute_type<In>::type;

	const auto largest = static_cast<compute_type>(m_largest);
	const auto divisor = static_cast<compute_type>(m_divisor);

	const auto result = make_strided_pointer_iterator(
		std::get<0>(pointers),
		std::get<0>(strides)
	);
	const auto value = make_strided_pointer_iterator(
		std::get<1>(pointers),
		std::get<1>(strides)
	);

	for (std::size_t i = 0; i < count; ++i)
	{
		const auto n = static_cast<std::ptrdiff_t>(i);
		const auto element = static_cast<compute_type>(load(&value[n]));
		store(&result[n], std::exp(element - largest) / divisor);
	}
}

} // namespace cpu
} // namespace rexlib
