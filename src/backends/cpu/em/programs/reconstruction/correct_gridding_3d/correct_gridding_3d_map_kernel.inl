// SPDX-License-Identifier: GPL-3.0-only

#include "correct_gridding_3d_map_kernel.hpp"

#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>
#include <backends/cpu/numerical/load_store.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
correct_gridding_3d_map_kernel<T>::correct_gridding_3d_map_kernel(
	const std::array<const double*, 3> &factors
) noexcept
	: m_factors(factors)
{
}

template <typename T>
template <typename OutputStride, typename InputStride>
inline
void correct_gridding_3d_map_kernel<T>::operator()(
	const std::tuple<T*, const T*> &pointers,
	const std::tuple<OutputStride, InputStride> &strides,
	std::size_t count,
	const multidimensional_index &index
) const noexcept
{
	const auto results = make_strided_pointer_iterator(
		std::get<0>(pointers),
		std::get<0>(strides)
	);
	const auto volume = make_strided_pointer_iterator(
		std::get<1>(pointers),
		std::get<1>(strides)
	);
	const auto *z = m_factors[0];
	const auto *y = m_factors[1];
	const auto *x = m_factors[2];

	if (index.get_inner_axis() == 2)
	{
		const auto *row = x + index[2];
		const auto leading = z[index[0]] * y[index[1]];
		for (std::size_t i = 0; i < count; ++i)
		{
			const auto position = static_cast<std::ptrdiff_t>(i);
			const auto value = static_cast<double>(load(&volume[position]));
			const auto factor = leading * row[i];
			store(&results[position], static_cast<T>(value / factor));
		}
		return;
	}

	std::array<std::size_t, 3> at = {{ index[0], index[1], index[2] }};
	const auto inner = index.get_inner_axis();
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto position = static_cast<std::ptrdiff_t>(i);
		const auto value = static_cast<double>(load(&volume[position]));
		const auto factor = (z[at[0]] * y[at[1]]) * x[at[2]];
		store(&results[position], static_cast<T>(value / factor));
		if (inner < 3)
		{
			++at[inner];
		}
	}
}

} // namespace cpu
} // namespace rexlib
