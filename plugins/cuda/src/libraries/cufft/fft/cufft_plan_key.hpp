// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../skeletons/fourier/fourier_transform_geometry.hpp"

#include <rexlib/core/dispatch/program_cache_key.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include <cstddef>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The key of a @ref cufft_plan in a program cache.
 *
 * A cache serves every device of a dispatcher and a plan runs on the device
 * it was made on, so the key names the device. It does not name the
 * direction, which each transform is given.
 */
class cufft_plan_key final
	: public program_cache_key
{
public:
	/**
	 * @brief Name a plan.
	 *
	 * @param ordinal The device of the plan.
	 * @param complex_type The element type of the plan.
	 * @param geometry The batch of transforms of the plan.
	 */
	cufft_plan_key(
		int ordinal,
		numerical_type complex_type,
		const fourier_transform_geometry &geometry
	) noexcept;

	std::size_t hash() const noexcept override;
	bool equals(const program_cache_key &other) const noexcept override;

private:
	int m_ordinal;
	numerical_type m_complex_type;
	fourier_transform_geometry m_geometry;
};

} // namespace cuda
} // namespace rexlib
