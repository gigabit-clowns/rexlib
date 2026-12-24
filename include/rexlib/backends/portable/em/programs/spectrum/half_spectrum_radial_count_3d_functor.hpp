// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "half_spectrum_frequencies.hpp"

#include "../../../annotations.hpp"

#include <cstddef>

namespace rexlib
{
namespace portable
{

/**
 * @brief The number of frequencies of the spectrum of a volume in a shell.
 *
 * Computes for one shell what the `half_spectrum_radial_count_3d` operation
 * computes for each. It holds the extent of the operation and takes the
 * shell. The shells and what an element of a half spectrum counts for are
 * those of @ref half_spectrum_frequencies.
 *
 * @tparam T The type of the counts, a floating point one.
 */
template <typename T>
class half_spectrum_radial_count_3d_functor
{
public:
	/**
	 * @brief Construct the functor of a volume.
	 *
	 * @param extent The number of voxels N along each axis. Positive.
	 */
	REXLIB_PORTABLE_FUNCTION
	explicit half_spectrum_radial_count_3d_functor(std::size_t extent) noexcept;

	/**
	 * @brief Count the frequencies of a shell.
	 *
	 * @param shell The shell. At most N / 2.
	 * @return T The count, rounded to the nearest value of T.
	 */
	REXLIB_PORTABLE_FUNCTION
	T operator()(std::size_t shell) const noexcept;

private:
	half_spectrum_frequencies m_frequencies;
};

} // namespace portable
} // namespace rexlib

#include "half_spectrum_radial_count_3d_functor.inl"
