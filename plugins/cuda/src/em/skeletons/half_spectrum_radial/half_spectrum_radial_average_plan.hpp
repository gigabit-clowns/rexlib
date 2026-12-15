// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "half_spectrum_radial_average_launcher.hpp"

#include "../../../skeletons/batched_core/batched_core_plan.hpp"

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief What a radial average walks, and how its threads share it out.
 *
 * A thread takes a batch element, a slab and a shell, sums the elements of
 * the shell within the slab in the order of the CPU and leaves the sum in
 * scratch, adjacent threads taking adjacent shells; a second launch adds
 * the slabs of each shell in order. The work is shared out by the shape
 * alone, and every thread gives the CPU's bits.
 */
class half_spectrum_radial_average_plan
{
public:
	/**
	 * @brief Make the plan.
	 *
	 * @param plan The batch elements and the cores: an output of one axis,
	 * the averages, and an input of two or three, the half spectrum.
	 * @param scratch_limit The bytes of scratch past which the batch
	 * elements are taken in groups.
	 * @throws std::invalid_argument If the half spectrum has neither two
	 * nor three axes, or if its core is not that of a signal of N samples
	 * along each axis, N at least one.
	 */
	half_spectrum_radial_average_plan(
		batched_core_plan plan,
		std::size_t scratch_limit
	);

	/**
	 * @brief Get the batch elements and the cores.
	 *
	 * @return const batched_core_plan& The plan.
	 */
	const batched_core_plan& get_batched_core_plan() const noexcept;

	/**
	 * @brief Get what the kernels take of the half spectrum.
	 *
	 * @return const half_spectrum_radial_average_geometry& The geometry.
	 */
	const half_spectrum_radial_average_geometry& get_geometry() const noexcept;

	/**
	 * @brief Get the batch elements taken at a time.
	 *
	 * @return std::uint64_t As many as the scratch limit holds, at least
	 * one and at most those of a launch.
	 */
	std::uint64_t get_group_size() const noexcept;

	/**
	 * @brief Get the scratch the program asks for.
	 *
	 * @return std::size_t The bytes of a group's partial sums, zero
	 * without a batch element.
	 */
	std::size_t get_scratch_size() const noexcept;

private:
	batched_core_plan m_plan;
	half_spectrum_radial_average_geometry m_geometry;
	std::uint64_t m_group_size;
	std::size_t m_scratch_size;
};

} // namespace cuda
} // namespace rexlib
