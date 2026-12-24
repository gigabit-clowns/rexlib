// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "half_spectrum_radial_average_launcher.hpp"
#include "half_spectrum_radial_average_plan.hpp"

#include "../../../hardware/stream_program.hpp"

#include <rexlib/core/hardware/program_scratch_requirement.hpp>

#include <cstddef>
#include <memory>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Averages one or several half spectra of two or three axes over
 * their frequency shells, with the CPU's bits.
 *
 * Each group of batch elements takes two launches in stream order, over
 * one scratch buffer that every group reuses: the sums of the slabs, then
 * their fold. Without a batch element nothing is launched.
 *
 * @tparam Inputs Number of half spectra.
 */
template <std::size_t Inputs>
class half_spectrum_radial_average_program final
	: public stream_program
{
public:
	/**
	 * @brief Construct a program.
	 *
	 * @param plan The plan.
	 * @param launcher The launcher, for the element type of the operands,
	 * with its functions.
	 */
	half_spectrum_radial_average_program(
		half_spectrum_radial_average_plan<Inputs> plan,
		half_spectrum_radial_average_launcher<Inputs> launcher
	);

	span<const program_scratch_requirement>
	get_scratch_requirements() const override;

	void launch(
		span<const std::shared_ptr<buffer>> output_operands,
		span<const std::shared_ptr<const buffer>> input_operands,
		span<const std::shared_ptr<buffer>> scratch_operands,
		const launch_context &context
	) const override;

private:
	half_spectrum_radial_average_plan<Inputs> m_plan;
	half_spectrum_radial_average_launcher<Inputs> m_launcher;
	std::vector<program_scratch_requirement> m_scratch_requirements;
};

} // namespace cuda
} // namespace rexlib

#include "half_spectrum_radial_average_program.inl"
