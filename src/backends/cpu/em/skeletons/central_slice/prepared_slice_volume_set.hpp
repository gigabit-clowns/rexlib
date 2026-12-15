// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volume.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <array>
#include <complex>
#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The prepared forms of the volumes of a volume operand, by where
 * each volume starts in it.
 *
 * @tparam T The real type of the volumes.
 */
template <typename T>
class prepared_slice_volume_set
{
public:
	using complex_type = std::complex<T>;

	/**
	 * @brief Allocate the forms of the volumes, with undefined contents.
	 *
	 * @param offsets Where each volume starts in the operand, in elements,
	 * ascending and distinct.
	 * @param extent The extent N of the volumes. Positive.
	 * @param guard The number of guard planes of each form.
	 *
	 * @throws std::bad_alloc If there is no memory for the forms.
	 */
	prepared_slice_volume_set(
		std::vector<std::ptrdiff_t> offsets,
		std::size_t extent,
		std::size_t guard
	);

	/**
	 * @brief Write the forms of the volumes of an operand.
	 *
	 * @param operand The operand, at its element 0.
	 * @param strides The strides of each volume along z, y and x, in
	 * elements.
	 * @param schedule The threads to spread each volume over.
	 */
	void fill(
		const complex_type *operand,
		const std::array<std::ptrdiff_t, 3> &strides,
		const loop_schedule &schedule
	);

	/**
	 * @brief Get the form of a volume.
	 *
	 * @param offset Where the volume starts in the operand, in elements.
	 * One of the offsets of the set.
	 * @return const prepared_slice_volume<T>& The form.
	 */
	const prepared_slice_volume<T>& find(std::ptrdiff_t offset) const noexcept;

	/**
	 * @brief Get the number of guard planes of the forms.
	 *
	 * @return std::size_t The number of planes.
	 */
	std::size_t get_guard() const noexcept;

private:
	std::vector<std::ptrdiff_t> m_offsets;
	std::vector<prepared_slice_volume<T>> m_volumes;
	std::size_t m_guard;
};

} // namespace cpu
} // namespace rexlib

#include "prepared_slice_volume_set.inl"
