// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>

#include <core/layout/operand_core.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief How the transfer images of a call are stored, and which of their
 * samples the call reads.
 *
 * @see spectrum_transfer_reader
 */
class spectrum_transfer_table
{
public:
	/**
	 * @brief Construct the table of a call.
	 *
	 * @param core The core of the images, of extents (n, n / 2 + 1).
	 * @param disc The samples of an image the call reads.
	 */
	spectrum_transfer_table(const operand_core &core, const slice_disc &disc);

	/**
	 * @brief Get the core of the images.
	 *
	 * @return const operand_core& The core.
	 */
	const operand_core& get_core() const noexcept;

	/**
	 * @brief Get the samples of an image the call reads.
	 *
	 * @return const slice_disc& The samples.
	 */
	const slice_disc& get_disc() const noexcept;

	/**
	 * @brief Tell whether the images are read where they are.
	 *
	 * @return bool True when an image is n contiguous rows of n / 2 + 1
	 * values.
	 */
	bool is_contiguous() const noexcept;

private:
	operand_core m_core;
	slice_disc m_disc;
};

} // namespace cpu
} // namespace rexlib
