// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/half_spectrum_radial/radial_half_spectrum_map_kernel.hpp> // editorconfig-checker-disable-line

#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Makes the map of every half spectrum from the values of its
 * shells.
 *
 * It is the maker of a core_map_kernel: for every batch element it makes
 * the run kernel that spreads the values placed there.
 */
class radial_half_spectrum_map_maker
{
public:
	/**
	 * @brief Construct the maker of a program.
	 *
	 * @param extent The number of samples N along each axis of the signal.
	 * @param profile_stride The stride of the values of the shells, in
	 * elements.
	 */
	radial_half_spectrum_map_maker(
		std::size_t extent,
		std::ptrdiff_t profile_stride
	) noexcept;

	/**
	 * @brief Make the map of a batch element.
	 *
	 * @tparam T The real type of the values.
	 * @param inputs The values of the shells, placed at the batch element.
	 * @return radial_half_spectrum_map_kernel<T> The map.
	 */
	template <typename T>
	radial_half_spectrum_map_kernel<T> make_map(
		const std::tuple<const T*> &inputs
	) const noexcept;

private:
	std::size_t m_extent;
	std::ptrdiff_t m_profile_stride;
};

} // namespace cpu
} // namespace rexlib

#include "radial_half_spectrum_map_maker.inl"
