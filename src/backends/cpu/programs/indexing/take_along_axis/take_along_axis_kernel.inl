// SPDX-License-Identifier: GPL-3.0-only

#include "take_along_axis_kernel.hpp"

#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>

#include <rexlib/backends/portable/programs/indexing/along_axis_position.hpp>

namespace rexlib
{
namespace cpu
{

inline
take_along_axis_kernel::take_along_axis_kernel(
	std::ptrdiff_t stride,
	std::size_t extent
) noexcept
	: m_stride(stride)
	, m_extent(static_cast<std::int64_t>(extent))
{
}

template <
	typename T,
	typename ResultStride,
	typename LineStride,
	typename PositionStride
>
inline
void take_along_axis_kernel::operator()(
	const std::tuple<T*, const T*, const std::int64_t*> &pointers,
	const std::tuple<ResultStride, LineStride, PositionStride> &strides,
	std::size_t count
) const noexcept
{
	const auto result = make_strided_pointer_iterator(
		std::get<0>(pointers),
		std::get<0>(strides)
	);
	const auto lines = make_strided_pointer_iterator(
		std::get<1>(pointers),
		std::get<1>(strides)
	);
	const auto positions = make_strided_pointer_iterator(
		std::get<2>(pointers),
		std::get<2>(strides)
	);

	for (std::size_t i = 0; i < count; ++i)
	{
		const auto n = static_cast<std::ptrdiff_t>(i);
		const auto taken =
			portable::along_axis_position(positions[n], m_extent);
		const T *line = &lines[n];
		result[n] = line[static_cast<std::ptrdiff_t>(taken) * m_stride];
	}
}

} // namespace cpu
} // namespace rexlib
