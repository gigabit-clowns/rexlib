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
 *
 * @tparam Inputs Number of half spectra.
 */
template <std::size_t Inputs>
class half_spectrum_radial_average_plan
{
public:
	/**
	 * @brief Make the plan.
	 *
	 * @param plan The batch elements and the cores: an output of one axis,
	 * the averages, and inputs of two or three, the half spectra.
	 * @param partial_size The bytes a slab of a batch element leaves in
	 * scratch for a shell.
	 * @param scratch_limit The bytes of scratch past which the batch
	 * elements are taken in groups.
	 * @pre Each half spectrum is that of a signal of N samples along each
	 * axis, N at least one and the same for all, and the averages have
	 * N / 2 + 1 elements.
	 */
	half_spectrum_radial_average_plan(
		batched_core_plan plan,
		std::size_t partial_size,
		std::size_t scratch_limit
	);

	/**
	 * @brief Get the batch elements and the cores.
	 *
	 * @return const batched_core_plan& The plan.
	 */
	const batched_core_plan& get_batched_core_plan() const noexcept;

	/**
	 * @brief Get what the kernels take of the half spectra.
	 *
	 * @return const half_spectrum_radial_average_geometry<Inputs>& The
	 * geometry.
	 */
	const half_spectrum_radial_average_geometry<Inputs>&
	get_geometry() const noexcept;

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
	static half_spectrum_radial_average_geometry<Inputs> make_geometry(
		const batched_core_plan &plan
	);

	batched_core_plan m_plan;
	half_spectrum_radial_average_geometry<Inputs> m_geometry;
	std::uint64_t m_group_size;
	std::size_t m_scratch_size;
};

} // namespace cuda
} // namespace rexlib

#include "half_spectrum_radial_average_plan.inl"
