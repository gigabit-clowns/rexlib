// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_2d_map_kernel.hpp"

#include <backends/cpu/em/parameters/ctf_optics/contrast_transfer_function_2d_run.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>

#include <algorithm>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
ctf_2d_map_kernel<T>::ctf_2d_map_kernel(
	unary_run_function<T> sine,
	const portable::contrast_transfer_function_2d<T> &function,
	std::size_t extent
) noexcept
	: m_sine(sine)
	, m_function(function)
	, m_extent(extent)
	, m_first_negative_row((extent + 1) / 2)
{
}

template <typename T>
template <typename Stride>
inline
void ctf_2d_map_kernel<T>::operator()(
	const std::tuple<T*> &pointers,
	const std::tuple<Stride> &strides,
	std::size_t count,
	const multidimensional_index &index
) const noexcept
{
	const auto row = index[0];
	const auto k_x = static_cast<T>(index[1]);
	const auto values = make_strided_pointer_iterator(
		std::get<0>(pointers),
		std::get<0>(strides)
	);

	if (index.get_inner_axis() != 0)
	{
		const auto k_y = compute_row_frequency(row);
		evaluate_run_along_x(m_sine, m_function, k_x, k_y, count, values);
		return;
	}

	// The frequencies of a column increase by one but for the jump to the
	// first negative one.
	const auto nonnegative = row < m_first_negative_row
		? std::min(m_first_negative_row - row, count)
		: std::size_t(0);
	evaluate_run_along_y(
		m_sine,
		m_function,
		k_x,
		compute_row_frequency(row),
		nonnegative,
		values
	);
	evaluate_run_along_y(
		m_sine,
		m_function,
		k_x,
		compute_row_frequency(row + nonnegative),
		count - nonnegative,
		values + static_cast<std::ptrdiff_t>(nonnegative)
	);
}

template <typename T>
inline
T ctf_2d_map_kernel<T>::compute_row_frequency(std::size_t row) const noexcept
{
	return row < m_first_negative_row
		? static_cast<T>(row)
		: static_cast<T>(row) - static_cast<T>(m_extent);
}

} // namespace cpu
} // namespace rexlib
