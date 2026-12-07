// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/slice_matching_layout_plan.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/loops/layouts/operand_core.hpp>

#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Writes the outputs of a kept slice of a slice matching.
 *
 * A kept slice has one sum per sample of the outputs: element by element
 * in the order of the element layout, within an element output by output,
 * and within an output in the row-major order of its core. A write sets
 * every sample of the outputs to its accumulator plus its sum, added in
 * double precision.
 *
 * @tparam T The real type of the outputs.
 */
template <typename T>
class slice_sum_writer
{
public:
	/**
	 * @brief Construct a writer.
	 *
	 * The plan is read for as long as the writer is used.
	 *
	 * @param plan The plan of the operands.
	 */
	explicit slice_sum_writer(const slice_matching_layout_plan &plan);

	/**
	 * @brief Write the outputs of a kept slice.
	 *
	 * An output may be its accumulator.
	 *
	 * @param outputs The outputs, at the kept slice.
	 * @param accumulators The accumulators, at the kept slice.
	 * @param sums The sums of the kept slice.
	 */
	void write(
		span<T *const> outputs,
		span<const T *const> accumulators,
		const double *sums
	);

private:
	static std::size_t append_core_offsets(
		const operand_core &core,
		std::vector<std::ptrdiff_t> &offsets
	);

	const slice_matching_layout_plan *m_plan;
	std::vector<std::ptrdiff_t> m_run_strides;
	std::vector<std::ptrdiff_t> m_output_offsets;
	std::vector<std::ptrdiff_t> m_accumulator_offsets;
	std::vector<std::size_t> m_sample_counts;
	joint_cursor m_cursor;
};

} // namespace cpu
} // namespace rexlib

#include "slice_sum_writer.inl"
