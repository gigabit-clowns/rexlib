// SPDX-License-Identifier: GPL-3.0-only

#include "standardization_map_kernel.hpp"

#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>

#include <rexlib/core/platform/constexpr.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace rexlib
{
namespace cpu
{

inline
standardization_map_kernel::standardization_map_kernel(
	double mean,
	double scale,
	double lower_bound,
	double upper_bound,
	std::uint64_t key,
	std::uint64_t counter,
	const standard_normal_run &draws
) noexcept
	: m_mean(mean)
	, m_scale(scale)
	, m_lower_bound(lower_bound)
	, m_upper_bound(upper_bound)
	, m_key(key)
	, m_counter(counter)
	, m_draws(draws)
{
}

template <
	typename Out,
	typename In,
	typename OutStride,
	typename InStride,
	typename IndexRun
>
inline
void standardization_map_kernel::operator()(
	const std::tuple<Out*, const In*> &pointers,
	const std::tuple<OutStride, InStride> &strides,
	std::size_t count,
	const IndexRun &index
) const
{
	using compute_type = typename element_compute_type<In>::type;

	const auto mean = static_cast<compute_type>(m_mean);
	const auto scale = static_cast<compute_type>(m_scale);
	const auto lower_bound = static_cast<compute_type>(m_lower_bound);
	const auto upper_bound = static_cast<compute_type>(m_upper_bound);

	const auto result = make_strided_pointer_iterator(
		std::get<0>(pointers),
		std::get<0>(strides)
	);
	const auto value = make_strided_pointer_iterator(
		std::get<1>(pointers),
		std::get<1>(strides)
	);

	using flag_type = typename std::conditional<
		sizeof(compute_type) == sizeof(std::uint64_t),
		std::uint64_t,
		std::uint32_t
	>::type;

	// A guess. It is not tuned to any machine.
	REXLIB_CONST_CONSTEXPR std::size_t block_size = 64;

	// NOLINTBEGIN(cppcoreguidelines-pro-type-member-init)
	std::array<compute_type, block_size> standardized;
	std::array<std::ptrdiff_t, block_size> positions;
	std::array<std::uint64_t, block_size> counters;
	std::array<double, block_size> values;
	// NOLINTEND(cppcoreguidelines-pro-type-member-init)
	std::size_t pending = 0;
	const auto replace_pending = [&]
	{
		m_draws(m_key, counters.data(), pending, values.data());
		for (std::size_t j = 0; j < pending; ++j)
		{
			store(
				&result[positions[j]],
				static_cast<compute_type>(values[j])
			);
		}
		pending = 0;
	};

	for (std::size_t begin = 0; begin < count; begin += block_size)
	{
		const auto size = std::min<std::size_t>(count - begin, block_size);
		const auto first = static_cast<std::ptrdiff_t>(begin);

		flag_type replaced = 0;
		for (std::size_t i = 0; i < size; ++i)
		{
			const auto n = first + static_cast<std::ptrdiff_t>(i);
			standardized[i] =
				(static_cast<compute_type>(load(&value[n])) - mean) * scale;
			replaced |= static_cast<flag_type>(
				!is_kept(standardized[i], lower_bound, upper_bound)
			);
		}
		for (std::size_t i = 0; i < size; ++i)
		{
			const auto n = first + static_cast<std::ptrdiff_t>(i);
			store(&result[n], standardized[i]);
		}

		if (replaced == 0)
		{
			continue;
		}

		for (std::size_t i = 0; i < size; ++i)
		{
			if (is_kept(standardized[i], lower_bound, upper_bound))
			{
				continue;
			}
			positions[pending] = first + static_cast<std::ptrdiff_t>(i);
			counters[pending] =
				m_counter + index.advanced(begin + i).get_index();
			++pending;
			if (pending == block_size)
			{
				replace_pending();
			}
		}
	}

	if (pending > 0)
	{
		replace_pending();
	}
}

template <typename T>
inline
bool standardization_map_kernel::is_kept(
	T standardized,
	T lower_bound,
	T upper_bound
) const noexcept
{
	return
		(standardized >= lower_bound) &
		(standardized <= upper_bound) &
		(std::abs(standardized) <= std::numeric_limits<T>::max());
}

} // namespace cpu
} // namespace rexlib
