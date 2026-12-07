// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The weight of each sample of a slice in a match.
 *
 * The sample of the frequency k weighs m(k) r(|k|). The multiplicity m is
 * 1 in the column k_x = 0 and 2 elsewhere. r is the radial weight of the
 * shell of the sample. The weights cover the disc of the last shell whose
 * radial weight is not 0.
 *
 * @tparam T The type of the weights.
 */
template <typename T>
class slice_match_weights
{
public:
	/**
	 * @brief Construct the weights of an empty disc.
	 *
	 * @param extent The extent n of the slice.
	 */
	explicit slice_match_weights(std::size_t extent);

	/**
	 * @brief Set the radial weights.
	 *
	 * @param radial The weight of the shell 0, of n / 2 + 1 shells.
	 * @param radial_stride The distance between the weights of two shells,
	 * in elements.
	 */
	void set_radial_weights(const T *radial, std::ptrdiff_t radial_stride);

	/**
	 * @brief Get the disc the weights cover.
	 *
	 * @return const slice_disc& The disc.
	 */
	const slice_disc& get_disc() const noexcept;

	/**
	 * @brief Get the weights of a row.
	 *
	 * @param row The row, as the half spectrum stores it.
	 * @return const T* The weights of the samples of the row within the
	 * disc, from the column 0.
	 */
	const T* get_row(std::size_t row) const noexcept;

private:
	std::size_t m_extent;
	slice_disc m_disc;
	std::vector<T> m_weights;
};

} // namespace cpu
} // namespace rexlib

#include "slice_match_weights.inl"
