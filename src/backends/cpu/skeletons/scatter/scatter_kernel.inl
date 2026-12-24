// SPDX-License-Identifier: GPL-3.0-only

#include "scatter_kernel.hpp"

#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/backends/portable/programs/indexing/along_axis_position.hpp>
#include <rexlib/backends/portable/programs/reduction/accumulate.hpp>

#include <type_traits>

namespace rexlib
{
namespace cpu
{

template <typename Reducer>
inline
scatter_kernel<Reducer>::scatter_kernel(
	std::ptrdiff_t stride,
	std::size_t extent
) noexcept
	: m_reducer()
	, m_stride(stride)
	, m_extent(static_cast<std::int64_t>(extent))
{
}

template <typename Reducer>
template <
	typename T,
	typename LineStride,
	typename AddendStride,
	typename PositionStride
>
inline
void scatter_kernel<Reducer>::operator()(
	const std::tuple<T*, const T*, const std::int64_t*> &pointers,
	const std::tuple<LineStride, AddendStride, PositionStride> &strides,
	std::size_t count
) const noexcept
{
	const auto lines = make_strided_pointer_iterator(
		std::get<0>(pointers),
		std::get<0>(strides)
	);
	const auto addends = make_strided_pointer_iterator(
		std::get<1>(pointers),
		std::get<1>(strides)
	);
	const auto positions = make_strided_pointer_iterator(
		std::get<2>(pointers),
		std::get<2>(strides)
	);
	const auto stride = m_stride;
	const auto extent = m_extent;

	for (std::size_t i = 0; i < count; ++i)
	{
		const auto n = static_cast<std::ptrdiff_t>(i);
		const auto taken =
			portable::along_axis_position(positions[n], extent);
		T *line = &lines[n];
		accumulate(
			line + static_cast<std::ptrdiff_t>(taken) * stride,
			&addends[n]
		);
	}
}

template <typename Reducer>
template <typename T, typename LineStride, typename AddendStride>
inline
void scatter_kernel<Reducer>::operator()(
	const std::tuple<T*, const T*, const std::int64_t*> &pointers,
	const std::tuple<
		LineStride,
		AddendStride,
		broadcasting_stride_tag
	> &strides,
	std::size_t count
) const noexcept
{
	const auto taken =
		portable::along_axis_position(*std::get<2>(pointers), m_extent);
	const auto targets = make_strided_pointer_iterator(
		std::get<0>(pointers) + static_cast<std::ptrdiff_t>(taken) * m_stride,
		std::get<0>(strides)
	);
	const auto addends = make_strided_pointer_iterator(
		std::get<1>(pointers),
		std::get<1>(strides)
	);

	for (std::size_t i = 0; i < count; ++i)
	{
		const auto n = static_cast<std::ptrdiff_t>(i);
		accumulate(&targets[n], &addends[n]);
	}
}

template <typename Reducer>
template <typename T>
inline
void scatter_kernel<Reducer>::accumulate(
	T *target,
	const T *addend
) const noexcept
{
	using accumulator_type = typename element_compute_type<T>::type;
	static_assert(
		std::is_same<
			typename Reducer::template accumulator_type<
				accumulator_type,
				accumulator_type
			>,
			accumulator_type
		>::value,
		"scatter_kernel: Expected the reducer to accumulate in the compute "
		"type of the result."
	);

	const accumulator_type next = portable::accumulate(
		m_reducer,
		static_cast<accumulator_type>(load(target)),
		load(addend)
	);
	store(target, next);
}

} // namespace cpu
} // namespace rexlib
