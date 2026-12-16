// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../skeletons/central_slice/slice_insertion_launchers.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The prepare stages of insert_weighted_slices.
 */
struct insert_weighted_slices_prepare_launchers
{
	/**
	 * @brief Find the stage of a real type.
	 *
	 * @return slice_insertion_prepare_launcher The stage; null if there is
	 * none.
	 */
	static slice_insertion_prepare_launcher find(
		numerical_type real_type
	) noexcept;
};

} // namespace cuda
} // namespace rexlib
