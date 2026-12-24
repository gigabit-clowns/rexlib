// SPDX-License-Identifier: GPL-3.0-only

#include "exponential_sum_run_kernel.hpp"

#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/core/platform/constexpr.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace rexlib
{
namespace cpu
{

namespace detail
{

/// Elements whose exponentials are evaluated at once. A guess. It is not
/// tuned to any machine.
REXLIB_CONST_CONSTEXPR std::size_t exponential_sum_block_size = 128;

/// Lanes a block is summed and compared over. A guess. It is not tuned to
/// any machine.
REXLIB_CONST_CONSTEXPR std::size_t exponential_sum_lane_count = 16;

} // namespace detail

template <typename Kernel, typename T>
inline
exponential_sum_run_kernel<Kernel, T>::exponential_sum_run_kernel()
	: Kernel()
	, m_exp(resolve_run_function<T>(unary_elementary_function::exp))
{
}

template <typename Kernel, typename T>
template <typename In, typename Stride>
inline
void exponential_sum_run_kernel<Kernel, T>::combine_run(
	const std::tuple<accumulator_type*> &accumulators,
	const std::tuple<const In*> &inputs,
	const std::tuple<Stride> &strides,
	std::size_t count
) const
{
	REXLIB_CONST_CONSTEXPR auto block_size =
		detail::exponential_sum_block_size;

	const auto elements = make_strided_pointer_iterator(
		std::get<0>(inputs),
		std::get<0>(strides)
	);
	auto accumulator = *std::get<0>(accumulators);
	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init)
	std::array<T, block_size> values;
	for (std::size_t begin = 0; begin < count; begin += block_size)
	{
		const auto size = std::min<std::size_t>(count - begin, block_size);
		for (std::size_t i = 0; i < size; ++i)
		{
			values[i] = load(
				&elements[static_cast<std::ptrdiff_t>(begin + i)]
			);
		}
		combine_block(accumulator, values.data(), size);
	}
	*std::get<0>(accumulators) = accumulator;
}

template <typename Kernel, typename T>
template <typename In, typename KeptStride, typename ReducedStride>
inline
void exponential_sum_run_kernel<Kernel, T>::combine_strip(
	const std::tuple<accumulator_type*> &accumulators,
	const std::tuple<const In*> &inputs,
	const std::tuple<KeptStride> &kept_strides,
	const std::tuple<ReducedStride> &reduced_strides,
	std::size_t width,
	std::size_t count
) const
{
	REXLIB_CONST_CONSTEXPR auto block_size =
		detail::exponential_sum_block_size;

	const auto kept_stride = std::get<0>(kept_strides);
	for (std::size_t first = 0; first < width; first += block_size)
	{
		combine_strip_block(
			std::get<0>(accumulators) + first,
			std::get<0>(inputs) +
				static_cast<std::ptrdiff_t>(first) *
				static_cast<std::ptrdiff_t>(kept_stride),
			kept_stride,
			static_cast<std::ptrdiff_t>(std::get<0>(reduced_strides)),
			std::min<std::size_t>(width - first, block_size),
			count
		);
	}
}

template <typename Kernel, typename T>
inline
void exponential_sum_run_kernel<Kernel, T>::combine_block(
	accumulator_type &accumulator,
	T *values,
	std::size_t count
) const
{
	const portable::logsumexp_reducer reducer;
	const auto largest = find_largest(accumulator.largest, values, count);
	if (!std::isfinite(largest))
	{
		for (std::size_t i = 0; i < count; ++i)
		{
			accumulator = reducer.accumulate(accumulator, values[i]);
		}
		return;
	}

	// An element that becomes the largest counts beside the sum, once.
	auto position = count;
	if (largest > accumulator.largest)
	{
		position = static_cast<std::size_t>(
			std::find(values, values + count, largest) - values
		);
		accumulator = reducer.merge(
			accumulator,
			accumulator_type{ largest, 0.0 }
		);
	}

	for (std::size_t i = 0; i < count; ++i)
	{
		values[i] -= largest;
	}
	m_exp(values, values, count);
	if (position < count)
	{
		values[position] = T(0);
	}
	accumulator.sum += sum(values, count);
}

template <typename Kernel, typename T>
template <typename In, typename KeptStride>
inline
void exponential_sum_run_kernel<Kernel, T>::combine_strip_block(
	accumulator_type *accumulators,
	const In *input,
	KeptStride kept_stride,
	std::ptrdiff_t reduced_stride,
	std::size_t width,
	std::size_t count
) const
{
	REXLIB_CONST_CONSTEXPR auto block_size =
		detail::exponential_sum_block_size;

	const portable::logsumexp_reducer reducer;
	// NOLINTBEGIN(cppcoreguidelines-pro-type-member-init)
	std::array<T, block_size> largest;
	std::array<double, block_size> sums;
	std::array<T, block_size> values;
	std::array<T, block_size> exponentials;
	// NOLINTEND(cppcoreguidelines-pro-type-member-init)
	for (std::size_t j = 0; j < width; ++j)
	{
		largest[j] = accumulators[j].largest;
		sums[j] = accumulators[j].sum;
	}

	for (std::size_t e = 0; e < count; ++e)
	{
		const auto row = make_strided_pointer_iterator(
			input + static_cast<std::ptrdiff_t>(e) * reduced_stride,
			kept_stride
		);
		unsigned others = 0;
		for (std::size_t j = 0; j < width; ++j)
		{
			values[j] = load(&row[static_cast<std::ptrdiff_t>(j)]);
			const auto difference = values[j] - largest[j];
			exponentials[j] = difference < T(0) ? difference : T(0);
			others |= static_cast<unsigned>(!(values[j] < largest[j]));
		}
		m_exp(exponentials.data(), exponentials.data(), width);

		if (others == 0)
		{
			for (std::size_t j = 0; j < width; ++j)
			{
				sums[j] += static_cast<double>(exponentials[j]);
			}
			continue;
		}
		for (std::size_t j = 0; j < width; ++j)
		{
			if (values[j] < largest[j])
			{
				sums[j] += static_cast<double>(exponentials[j]);
				continue;
			}
			const auto merged = reducer.accumulate(
				accumulator_type{ largest[j], sums[j] },
				values[j]
			);
			largest[j] = merged.largest;
			sums[j] = merged.sum;
		}
	}

	for (std::size_t j = 0; j < width; ++j)
	{
		accumulators[j] = accumulator_type{ largest[j], sums[j] };
	}
}

template <typename Kernel, typename T>
inline
T exponential_sum_run_kernel<Kernel, T>::find_largest(
	T largest,
	const T *values,
	std::size_t count
) noexcept
{
	REXLIB_CONST_CONSTEXPR auto lane_count =
		detail::exponential_sum_lane_count;

	std::array<T, lane_count> lanes{};
	lanes.fill(largest);
	std::size_t i = 0;
	for (; i + lane_count <= count; i += lane_count)
	{
		for (std::size_t lane = 0; lane < lane_count; ++lane)
		{
			const auto value = values[i + lane];
			lanes[lane] = value > lanes[lane] ? value : lanes[lane];
		}
	}
	for (; i < count; ++i)
	{
		largest = values[i] > largest ? values[i] : largest;
	}
	for (const auto lane : lanes)
	{
		largest = lane > largest ? lane : largest;
	}
	return largest;
}

template <typename Kernel, typename T>
inline
double exponential_sum_run_kernel<Kernel, T>::sum(
	const T *values,
	std::size_t count
) noexcept
{
	REXLIB_CONST_CONSTEXPR auto lane_count =
		detail::exponential_sum_lane_count;

	std::array<double, lane_count> lanes{};
	std::size_t i = 0;
	for (; i + lane_count <= count; i += lane_count)
	{
		for (std::size_t lane = 0; lane < lane_count; ++lane)
		{
			lanes[lane] += static_cast<double>(values[i + lane]);
		}
	}
	double result = 0;
	for (; i < count; ++i)
	{
		result += static_cast<double>(values[i]);
	}
	for (const auto lane : lanes)
	{
		result += lane;
	}
	return result;
}

} // namespace cpu
} // namespace rexlib
