// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduction_accumulators.hpp"

#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/platform/constexpr.hpp>

#include <array>
#include <cstddef>
#include <tuple>
#include <utility>

namespace rexlib
{
namespace cpu
{
namespace detail
{

/**
 * @brief Drives a reduction over a planned iteration.
 *
 * Owns the traversal of both spaces and delegates every arithmetic decision to
 * @ref reduction_accumulators. The surviving space is walked strip by strip;
 * for each strip the reduced space is walked run by run and folded in.
 *
 * The traversal is a class so that the state each level needs, the layouts,
 * the cursors and the base pointers, is named once instead of being threaded
 * through argument lists that grow with every level.
 */
template <
	typename Kernel,
	typename IndexRun,
	typename Outputs,
	typename Inputs,
	typename KeptStrides,
	typename ReducedStrides
>
class reduction_loop_runner;

template <
	typename Kernel,
	typename IndexRun,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
class reduction_loop_runner<
	Kernel,
	IndexRun,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>
{
public:
	using output_pointers = std::tuple<Outs*...>;
	using input_pointers = std::tuple<const Ins*...>;
	using kept_strides = std::tuple<KeptStrides...>;
	using reduced_strides = std::tuple<ReducedStrides...>;

	using accumulators_type = reduction_accumulators<
		Kernel,
		output_pointers,
		input_pointers,
		kept_strides,
		reduced_strides
	>;
	using partial_buffers = typename accumulators_type::partial_buffers;

	reduction_loop_runner(
		const Kernel &kernel,
		const joint_layout &kept_layout,
		const joint_layout &reduced_layout,
		std::size_t reduction_count,
		const output_pointers &outputs,
		const input_pointers &inputs,
		const kept_strides &kept_inner_strides,
		const reduced_strides &reduced_inner_strides,
		const IndexRun &index_run
	);

	/**
	 * @brief Reduce into a range of the output elements.
	 *
	 * The range is over the surviving space, so it names a set of outputs.
	 * Two runners covering a range between them fill exactly the outputs one
	 * runner over the whole of it fills, each folded by one of them and in the
	 * order it would be folded serially. That is what lets the surviving space
	 * be shared out with no merging.
	 */
	void reduce_range(std::size_t begin, std::size_t end);

	/**
	 * @brief Fold one slice of the reduced space into a chunk's partials.
	 *
	 * Walks the whole surviving space, folds only `[begin, end)` of the
	 * reduced space into each strip, and leaves the accumulators in @p buffers
	 * for @ref merge_partials to finish.
	 *
	 * The accumulators are built in this runner's own strip and copied out
	 * once, rather than folded into @p buffers directly: this path is only
	 * taken when the surviving space is small, so several chunks' entries
	 * share a cache line and folding into them would be false sharing on the
	 * hottest variable of the loop.
	 */
	void fold_slice_into(
		std::size_t chunk,
		std::size_t kept_count,
		std::size_t begin,
		std::size_t end,
		partial_buffers &buffers
	);

	/**
	 * @brief Merge every chunk's partials and write the outputs.
	 */
	void merge_partials(
		std::size_t chunk_count,
		std::size_t kept_count,
		const partial_buffers &buffers
	);

private:
	static REXLIB_CONST_CONSTEXPR std::size_t input_count = sizeof...(Ins);
	static REXLIB_CONST_CONSTEXPR std::size_t strip_width =
		accumulators_type::capacity;

	using input_indices = std::index_sequence_for<Ins...>;
	using output_indices = std::index_sequence_for<Outs...>;
	using output_stride_array =
		typename accumulators_type::output_stride_array;

	/**
	 * @brief The outputs are operands of the kept layout, after the inputs.
	 */
	static output_stride_array read_output_strides(
		const joint_layout &kept_layout
	);

	/**
	 * @brief Position the reduced cursor where a fold is to start.
	 *
	 * Every strip folds the same stretch of the reduced space, so the cursor
	 * is placed once and copied back per strip. Seeking per strip would
	 * allocate per strip, seek() building a fresh cursor every call.
	 */
	void arm_reduced_space(std::size_t begin);

	/**
	 * @brief Walk a range of the surviving space, strip by strip.
	 *
	 * @param begin,end The range of the surviving space to walk.
	 * @param action Invoked per strip with the operand pointers displaced to
	 * its start, its position in the surviving space, and its width.
	 */
	template <typename Action>
	void for_each_strip(
		std::size_t begin,
		std::size_t end,
		const Action &action
	);

	template <typename Action>
	void for_each_strip_of_vector(
		std::size_t position,
		std::size_t vector_size,
		const Action &action
	);

	/**
	 * @brief Fold the whole reduced space into the current strip.
	 */
	void fold_whole_space(const input_pointers &inputs, std::size_t width);

	/**
	 * @brief Fold `[begin, end)` of the reduced space into the current strip.
	 *
	 * The index handed to the kernel is read off the reduced cursor, so it is
	 * absolute within the reduced space whatever slice is being folded.
	 */
	void fold_slice(
		const input_pointers &inputs,
		std::size_t width,
		std::size_t begin,
		std::size_t end
	);

	/**
	 * @brief Fold one run of the reduced space into the current strip.
	 *
	 * Handed over in passes no longer than the accumulators want to see at
	 * once, so that whatever they do with a run is bounded in what it spans.
	 * One pass for the whole run is the usual answer.
	 */
	void fold_run(
		const input_pointers &base,
		std::size_t width,
		std::size_t count,
		const IndexRun &index_run
	);

	input_pointers current_reduced_pointers(
		const input_pointers &inputs
	) const;

	IndexRun current_index_run() const;

	// NOLINTBEGIN(cppcoreguidelines-avoid-const-or-ref-data-members)
	const joint_layout &m_kept_layout;
	const joint_layout &m_reduced_layout;
	// NOLINTEND(cppcoreguidelines-avoid-const-or-ref-data-members)
	std::size_t m_reduction_count;
	output_pointers m_outputs;
	input_pointers m_inputs;
	kept_strides m_kept_strides;
	reduced_strides m_reduced_strides;
	IndexRun m_index_run;
	output_stride_array m_output_strides;
	accumulators_type m_accumulators;
	joint_cursor m_kept_cursor;
	joint_cursor m_reduced_cursor;
	joint_cursor m_reduced_origin;
	std::size_t m_reduced_run;
};

/**
 * @brief Build a runner for a set of operands, resolved strides and index
 * run.
 *
 * Spares every call site the runner's six template arguments, which are
 * deducible from what it is handed.
 */
template <
	typename Kernel,
	typename IndexRun,
	typename Outputs,
	typename Inputs,
	typename KeptStrides,
	typename ReducedStrides
>
reduction_loop_runner<
	Kernel,
	IndexRun,
	Outputs,
	Inputs,
	KeptStrides,
	ReducedStrides
>
make_reduction_runner(
	const Kernel &kernel,
	const joint_layout &kept_layout,
	const joint_layout &reduced_layout,
	std::size_t reduction_count,
	const Outputs &outputs,
	const Inputs &inputs,
	const KeptStrides &kept_strides,
	const ReducedStrides &reduced_strides,
	const IndexRun &index_run
);

} // namespace detail
} // namespace cpu
} // namespace rexlib

#include "reduction_loop_runner.inl"
