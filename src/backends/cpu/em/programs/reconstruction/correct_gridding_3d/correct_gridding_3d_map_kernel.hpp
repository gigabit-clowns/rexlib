// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/indices/multidimensional_index.hpp>

#include <array>
#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Run kernel multiplying a volume by a separable factor.
 *
 * The element at the index (i, j, k) is multiplied by (z[i] y[j]) x[k], in
 * double, with that association whichever axis a run goes along.
 *
 * @tparam T The real type of the volume.
 *
 * @see em::correct_gridding_3d_operation
 */
template <typename T>
class correct_gridding_3d_map_kernel
{
public:
	/**
	 * @brief Construct the map of one volume.
	 *
	 * @param factors The factors along z, y and x, one per index of each
	 * axis. They outlive the map.
	 */
	explicit correct_gridding_3d_map_kernel(
		const std::array<const double*, 3> &factors
	) noexcept;

	/**
	 * @brief Multiply a run of elements by their factors.
	 *
	 * @param pointers The first result element and the first volume element
	 * of the run.
	 * @param strides The strides of the result and of the volume, in
	 * elements.
	 * @param count The number of elements of the run.
	 * @param index The position of the run within the volume.
	 */
	template <typename OutputStride, typename InputStride>
	void operator()(
		const std::tuple<T*, const T*> &pointers,
		const std::tuple<OutputStride, InputStride> &strides,
		std::size_t count,
		const multidimensional_index &index
	) const noexcept;

private:
	std::array<const double*, 3> m_factors;
};

} // namespace cpu
} // namespace rexlib

#include "correct_gridding_3d_map_kernel.inl"
