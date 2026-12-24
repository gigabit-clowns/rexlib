// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "slice_entry.hpp"
#include "slice_image_summer.hpp"
#include "slice_insertion_tuning.hpp"
#include "summed_slice_run.hpp"

#include <backends/cpu/em/skeletons/central_slice/volume_tile.hpp>
#include <backends/cpu/em/skeletons/central_slice/volume_tiling.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/slice_insertion_layout_plan.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <complex>
#include <cstddef>
#include <tuple>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Runs a slice insertion over its operands.
 *
 * A call whose transforms each have one image and one shift first settles
 * every slice: its frame, its phase tables at its translation plus its
 * shift, its weight and its state under the sample weights. Then the tiles
 * of every accumulator are claimed by the threads of the pool, the heaviest
 * first, and each tile is copied from its accumulator, unless the output
 * is the accumulator itself, and receives every slice, in the order of the
 * slices.
 *
 * Any other call first sums the images of every transform, under their
 * shifts and weights, into one slice, and then inserts the summed slices
 * the same way. The transforms are taken in runs, in their order: as many
 * as the sum byte budget of the tuning holds, and one per accumulator at
 * least. The threads claim the slices of a run to sum. A run of fewer
 * slices than threads has each slice cut into blocks of rows, just enough
 * for the blocks of the run to occupy every thread, and the threads claim
 * the blocks instead. Either way a row of a summed slice is added by one
 * thread, in the order of its images and then of their shifts, so neither
 * the threads nor the budget change the result.
 *
 * A slice whose weight is 0 is not read on either path.
 *
 * A sample weight policy provides:
 * @code
 * // The parameters of the operation over slices of an extent, and how to
 * // make them.
 * class parameters_type;
 * static parameters_type make_parameters(
 *     const Op &operation,
 *     std::size_t extent
 * );
 *
 * // The positions, among the inputs, of the transforms, of the shifts, of
 * // the weights of the slices and of the radial weights, and of the inputs
 * // the state of a slice reads.
 * static const std::size_t transform_index;
 * static const std::size_t shift_index;
 * static const std::size_t weight_index;
 * static const std::size_t radial_index;
 * using state_input_indices_type = std::index_sequence<...>;
 *
 * // The state of one slice, built from the parameters, a pointer to each
 * // state input placed at the slice and then the operand_core of each state
 * // input.
 * template <typename T> class slice_state;
 *
 * // Fill the weights of a run of samples of one row of a slice.
 * template <typename T>
 * static void fill(
 *     const slice_state<T> &state,
 *     std::ptrdiff_t stored_row,
 *     double k_y,
 *     std::ptrdiff_t k_begin,
 *     std::size_t count,
 *     T *numerator_weights,
 *     T *denominator_weights
 * ) noexcept;
 * @endcode
 *
 * @tparam T The real type of the accumulators.
 * @tparam SampleWeight The sample weight policy: the weights of a sample in
 * the accumulators.
 */
template <typename T, typename SampleWeight>
class slice_insertion_functor
{
public:
	using complex_type = std::complex<T>;
	using parameters_type = typename SampleWeight::parameters_type;
	using slice_state_type = typename SampleWeight::template slice_state<T>;

	/**
	 * @brief Construct the functor of an operation.
	 *
	 * @param plan The plan of the operands.
	 * @param window The gridding window.
	 * @param parameters The parameters of the sample weights.
	 * @param tuning The sizing of the tiles and of the runs of summed
	 * slices.
	 */
	slice_insertion_functor(
		slice_insertion_layout_plan plan,
		const em::gridding_window &window,
		const parameters_type &parameters,
		const slice_insertion_tuning &tuning
	);

	/**
	 * @brief Run the insertion.
	 *
	 * @param outputs The numerator and the denominator.
	 * @param inputs The accumulators, the slices and the rest.
	 * @param pool The pool to spread the work over.
	 */
	template <typename... Outs, typename... Ins>
	void operator()(
		const std::tuple<Outs*...> &outputs,
		const std::tuple<const Ins*...> &inputs,
		std::tuple<>,
		thread_pool &pool
	) const;

private:
	template <typename Window, typename... Outs, typename... Ins>
	void run_with_window(
		const Window &window,
		const std::tuple<Outs*...> &outputs,
		const std::tuple<const Ins*...> &inputs,
		thread_pool &pool
	) const;

	template <typename Window, typename VolumePhase, typename... Ins>
	void run(
		const Window &window,
		const VolumePhase &phase,
		complex_type *numerator,
		T *denominator,
		const std::tuple<const Ins*...> &inputs,
		thread_pool &pool
	) const;

	template <typename Window, typename VolumePhase, typename... Ins>
	void run_direct(
		const Window &window,
		const VolumePhase &phase,
		const volume_tiling &tiling,
		complex_type *numerator,
		T *denominator,
		const std::tuple<const Ins*...> &inputs,
		thread_pool &pool
	) const;

	template <typename Window, typename VolumePhase, typename... Ins>
	void run_summed(
		const Window &window,
		const VolumePhase &phase,
		const volume_tiling &tiling,
		complex_type *numerator,
		T *denominator,
		const std::tuple<const Ins*...> &inputs,
		thread_pool &pool
	) const;

	template <typename... Ins>
	void settle_slices(
		const std::tuple<const Ins*...> &inputs,
		std::vector<slice_entry> &entries,
		std::vector<slice_state_type> &states,
		std::vector<complex_type> &phases,
		thread_pool &pool
	) const;

	std::size_t count_row_parts(
		std::size_t entry_count,
		std::size_t thread_count
	) const noexcept;

	template <typename... Ins>
	void start_sum(
		const std::tuple<const Ins*...> &inputs,
		std::size_t kept,
		std::size_t slice,
		slice_image_summer<T, SampleWeight> &summer,
		span<std::ptrdiff_t> offsets,
		summed_slice_run<T> &sums,
		std::size_t index
	) const;

	template <typename U>
	double read_transform(
		const U *transform,
		std::size_t row,
		std::size_t column
	) const noexcept;

	template <typename U>
	slice_frame make_frame(const U *transform) const noexcept;

	template <typename U>
	void fill_phases(
		const U *transform,
		double shift_x,
		double shift_y,
		complex_type *phases
	) const;

	template <typename Window, typename VolumePhase, typename... Ins>
	void insert_tile(
		const Window &window,
		const VolumePhase &phase,
		complex_type *numerator,
		T *denominator,
		const std::tuple<const Ins*...> &inputs,
		const std::vector<slice_entry> &entries,
		const std::vector<slice_state_type> &states,
		const std::vector<complex_type> &phases,
		std::size_t kept,
		const volume_tile &tile
	) const;

	template <typename Window, typename VolumePhase, typename... Ins>
	void insert_summed_tile(
		const Window &window,
		const VolumePhase &phase,
		complex_type *numerator,
		T *denominator,
		const std::tuple<const Ins*...> &inputs,
		const summed_slice_run<T> &sums,
		std::size_t slice_count,
		std::size_t kept,
		const volume_tile &tile,
		bool copies_accumulators
	) const;

	template <typename... Ins>
	void copy_accumulators(
		complex_type *numerator_tile,
		T *denominator_tile,
		const std::tuple<const Ins*...> &inputs,
		span<const std::ptrdiff_t> offsets,
		const volume_tile &tile
	) const noexcept;

	template <typename U>
	void copy_tile(
		U *output,
		const operand_core &output_core,
		const U *accumulator,
		const operand_core &accumulator_core,
		const volume_tile &tile
	) const noexcept;

	sincos_run_function<double> m_sincos;
	slice_insertion_layout_plan m_plan;
	em::gridding_window m_window;
	parameters_type m_parameters;
	slice_insertion_tuning m_tuning;
};

} // namespace cpu
} // namespace rexlib

#include "slice_insertion_functor.inl"
