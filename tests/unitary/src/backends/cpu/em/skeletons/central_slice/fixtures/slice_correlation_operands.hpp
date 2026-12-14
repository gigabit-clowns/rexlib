// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/slice_matching_layout_plan.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_shell_statistic.hpp>

#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/span.hpp>

#include "slice_matching_operands.hpp"

#include <array>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace rexlib
{
namespace test
{

/**
 * @brief Plan operands laid out as the inputs of correlate_ctf_slices.
 */
inline
cpu::slice_matching_layout_plan make_correlation_plan(
	span<const operand_descriptor> outputs,
	span<const operand_descriptor> inputs
)
{
	using statistic_type = cpu::slice_shell_statistic;

	const std::array<std::size_t, 9> core_ranks = {{
		1, 1, 2, 3, 2, 1, 1, 0, 1
	}};
	const std::array<std::size_t, 2> shift_inputs = {{
		statistic_type::shift_index,
		statistic_type::mark_index
	}};
	return cpu::slice_matching_layout_plan(
		outputs,
		inputs,
		make_span(core_ranks),
		statistic_type::image_index,
		statistic_type::volume_index,
		statistic_type::transform_index,
		make_span(shift_inputs)
	);
}

/**
 * @brief The buffers and descriptors of the correlation of a case, for a
 * program.
 *
 * The weights of the hypotheses are the scores of the case. The two
 * accumulators start at 0 and are the outputs.
 */
template <typename T>
class correlation_operands
{
public:
	/**
	 * @brief Lay out the operands of a case.
	 *
	 * @param data The case.
	 * @param sum_batch The batch extents of the accumulators.
	 */
	correlation_operands(
		const matching_case<T> &data,
		std::vector<std::size_t> sum_batch
	)
		: m_count(0)
	{
		const auto matching = make_matching_descriptors(data);
		sum_batch.push_back(data.get_slice_extent() / 2 + 1);
		m_count = count_elements(sum_batch);
		const auto sums = make_descriptor<T>(sum_batch, false);
		m_input_descriptors = {
			sums,
			sums,
			matching[1],
			matching[2],
			matching[3],
			matching[4],
			matching[5],
			matching[0],
			matching[6]
		};
		m_output_descriptors = { sums, sums };

		m_outputs = {
			make_buffer(std::vector<T>(m_count, T(0))),
			make_buffer(std::vector<T>(m_count, T(0)))
		};
		m_inputs = {
			m_outputs[0],
			m_outputs[1],
			make_buffer(data.get_images()),
			make_buffer(data.get_volumes()),
			make_buffer(data.get_transforms()),
			make_buffer(data.get_shifts()),
			make_buffer(data.get_parameters()),
			make_buffer(data.get_scores()),
			make_buffer(data.get_radial())
		};
	}

	const std::vector<operand_descriptor>& get_output_descriptors() const
	{
		return m_output_descriptors;
	}

	const std::vector<operand_descriptor>& get_input_descriptors() const
	{
		return m_input_descriptors;
	}

	/**
	 * @brief Run a program over the operands.
	 *
	 * @return The cross sums and the power sums.
	 */
	std::pair<std::vector<T>, std::vector<T>> execute(
		const cpu::cpu_program &program,
		cpu::thread_pool &pool
	) const
	{
		const std::vector<std::shared_ptr<buffer>> scratches;
		const std::vector<content_stamp> input_stamps(m_inputs.size());
		program.execute(
			make_span(m_outputs),
			make_span(m_inputs),
			make_span(input_stamps),
			make_span(scratches),
			pool
		);
		return {
			read_buffer<T>(*m_outputs[0], m_count),
			read_buffer<T>(*m_outputs[1], m_count)
		};
	}

private:
	std::size_t m_count;
	std::vector<operand_descriptor> m_input_descriptors;
	std::vector<operand_descriptor> m_output_descriptors;
	std::vector<std::shared_ptr<buffer>> m_outputs;
	std::vector<std::shared_ptr<const buffer>> m_inputs;
};

} // namespace test
} // namespace rexlib
