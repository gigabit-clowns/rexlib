// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "fourier_plan.hpp"
#include "fourier_scale_launch_table.hpp"

#include "../../hardware/stream_program.hpp"
#include "../../programs/assignment/copy/copy_launch_table.hpp"

#include <rexlib/core/hardware/program_scratch_requirement.hpp>
#include <rexlib/ops/fourier/fourier_normalization.hpp>

#include <optional>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Transforms one operand into another along up to three axes.
 *
 * Issues, in stream order: the copy of a staged input, the transforms of
 * every batch the host walks, then the last pass, which copies a staged
 * output over and scales it, or scales the output in place. A staged half
 * spectrum is scaled as it is copied instead, and the last pass only
 * copies. Asks for the
 * algorithm's work area as its first scratch buffer, when it needs one, and
 * for the staging buffer after it.
 *
 * @tparam Fft The Fourier transform algorithm, see
 * @ref complex_fourier_transform.
 */
template <typename Fft>
class fourier_program final
	: public stream_program
{
public:
	/**
	 * @brief Construct a program.
	 *
	 * @param plan The plan of the transform.
	 * @param fft The batch of transforms the algorithm prepared from the
	 * plan's geometry. Present exactly when the plan has a transform.
	 * @param direction Which way round to transform.
	 * @param scale The factor every transformed element is multiplied by.
	 * @param copy_in The copy from the type of the input to the type it is
	 * staged as: the output's for a complex transform, its own for a real
	 * one. Not null when the plan copies the input.
	 * @param copy The copy of the output's type into itself. Not null when
	 * the plan stages the output.
	 * @param scale_launcher The scaling of the type of the complex operand.
	 * Not null.
	 */
	fourier_program(
		fourier_plan plan,
		std::optional<Fft> fft,
		ops::fourier_direction direction,
		double scale,
		copy_launcher copy_in,
		copy_launcher copy,
		fourier_scale_launcher scale_launcher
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
	fourier_plan m_plan;
	std::optional<Fft> m_fft;
	ops::fourier_direction m_direction;
	double m_scale;
	copy_launcher m_copy_in;
	copy_launcher m_copy;
	fourier_scale_launcher m_scale_launcher;
	std::vector<program_scratch_requirement> m_scratch_requirements;
	bool m_has_work_area;
};

} // namespace cuda
} // namespace rexlib

#include "fourier_program.inl"
