// SPDX-License-Identifier: GPL-3.0-only

#include "radial_half_spectrum_map_kernel.hpp"

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_shell_run.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/backends/portable/numerical/rounded_square_root.hpp>

#include <cstdint>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
radial_half_spectrum_map_kernel<T>::radial_half_spectrum_map_kernel(
	const T *profile,
	std::ptrdiff_t profile_stride,
	std::size_t extent
) noexcept
	: m_profile(profile)
	, m_profile_stride(profile_stride)
	, m_frequencies(extent)
{
}

template <typename T>
template <typename Stride>
inline
void radial_half_spectrum_map_kernel<T>::operator()(
	const std::tuple<T*> &pointers,
	const std::tuple<Stride> &strides,
	std::size_t count,
	const multidimensional_index &index
) const noexcept
{
	const auto last_axis = index.get_rank() - 1;
	const auto inner_axis = index.get_inner_axis();
	const auto values = make_strided_pointer_iterator(
		std::get<0>(pointers),
		std::get<0>(strides)
	);

	// The squared radius of the axes the run does not walk, the last one
	// aside.
	std::uint64_t fixed_squared_radius = 0;
	for (std::size_t axis = 0; axis < last_axis; ++axis)
	{
		if (axis != inner_axis)
		{
			fixed_squared_radius += m_frequencies.square_frequency(index[axis]);
		}
	}

	if (inner_axis >= last_axis)
	{
		half_spectrum_shell_run run(fixed_squared_radius, index[last_axis]);
		for (std::size_t i = 0; i < count; ++i)
		{
			const auto position = static_cast<std::ptrdiff_t>(i);
			store(&values[position], read_shell(run.get_shell()));
			run.advance();
		}
		return;
	}

	const auto column = static_cast<std::uint64_t>(index[last_axis]);
	fixed_squared_radius += column * column;
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto squared_radius = fixed_squared_radius +
			m_frequencies.square_frequency(index[inner_axis] + i);
		const auto position = static_cast<std::ptrdiff_t>(i);
		store(
			&values[position],
			read_shell(static_cast<std::size_t>(
				portable::rounded_square_root(squared_radius)
			))
		);
	}
}

template <typename T>
inline
T radial_half_spectrum_map_kernel<T>::read_shell(
	std::size_t shell
) const noexcept
{
	if (shell >= m_frequencies.get_shell_count())
	{
		return T(0);
	}

	const auto offset = static_cast<std::ptrdiff_t>(shell) * m_profile_stride;
	return load(m_profile + offset);
}

} // namespace cpu
} // namespace rexlib
