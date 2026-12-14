// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/indices/multidimensional_index.hpp>

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_frequencies.hpp> // editorconfig-checker-disable-line

#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Run kernel spreading a value per frequency shell over a half
 * spectrum.
 *
 * Every element receives the value of the shell of its frequency, and 0
 * when its frequency belongs to no shell. A run goes along any axis of the
 * half spectrum, whichever the innermost axis of the traversal walks.
 *
 * @tparam T The real type of the values.
 *
 * @see em::radial_half_spectrum_3d_operation
 */
template <typename T>
class radial_half_spectrum_map_kernel
{
public:
	/**
	 * @brief Construct the map of one half spectrum.
	 *
	 * @param profile The value of the shell 0. One element per shell
	 * follows, N / 2 + 1 in all.
	 * @param profile_stride The stride of the values, in elements.
	 * @param extent The number of samples N along each axis of the signal.
	 */
	radial_half_spectrum_map_kernel(
		const T *profile,
		std::ptrdiff_t profile_stride,
		std::size_t extent
	) noexcept;

	/**
	 * @brief Write a run of elements of the half spectrum.
	 *
	 * @param pointers The first result element of the run.
	 * @param strides The stride of the result, in elements.
	 * @param count The number of elements of the run.
	 * @param index The position of the run within the half spectrum, of
	 * two or three axes.
	 */
	template <typename Stride>
	void operator()(
		const std::tuple<T*> &pointers,
		const std::tuple<Stride> &strides,
		std::size_t count,
		const multidimensional_index &index
	) const noexcept;

private:
	T read_shell(std::size_t shell) const noexcept;

	const T *m_profile;
	std::ptrdiff_t m_profile_stride;
	portable::half_spectrum_frequencies m_frequencies;
};

} // namespace cpu
} // namespace rexlib

#include "radial_half_spectrum_map_kernel.inl"
