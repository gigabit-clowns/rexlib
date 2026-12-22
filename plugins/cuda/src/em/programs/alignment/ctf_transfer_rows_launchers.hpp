// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../skeletons/central_slice/slice_matching_launchers.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The row sides of the matchings of slices with a CTF.
 */
struct ctf_transfer_rows_launchers
{
	/**
	 * @brief Find the row side of a real type.
	 *
	 * @return slice_matching_rows_launcher The row side; null if there is
	 * none.
	 */
	static slice_matching_rows_launcher find(
		numerical_type real_type
	) noexcept;
};

} // namespace cuda
} // namespace rexlib
