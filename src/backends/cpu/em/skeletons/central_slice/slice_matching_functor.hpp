// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volumes.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_extractor.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_tuning.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/slice_matching_layout_plan.hpp>
#include <rexlib/core/hardware/content_stamp.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <cstddef>
#include <memory>
#include <tuple>
#include <type_traits>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Matches the slices of volumes against images.
 *
 * A call reads the prepared forms of the volumes under the stamp the
 * command gives the volume operand, filled if they do not hold it, finds
 * the last shell any radial weight reaches and makes the transfer
 * images. Then its threads claim the kept slices, each thread with a task
 * of its own. When the reduced slices or the images of a kept slice
 * would occupy more threads than the kept slices do, one task runs the
 * kept slices in turn and spreads its inside over the threads
 * instead. So does a call with one kept slice. An element is summed in
 * an order the plan fixes, so the result does not depend on the number of
 * threads.
 *
 * @tparam T The real type of the operands.
 * @tparam Transfer The transfer of an image. See ctf_transfer, and
 * unit_transfer for one that reads no input.
 * @tparam Statistic The statistic of the hypotheses. See
 * slice_likelihood_statistic.
 *
 * @see slice_matching_task
 * @see em::match_ctf_slices_likelihood_operation
 */
template <typename T, typename Transfer, typename Statistic>
class slice_matching_functor
{
public:
	using parameters_type = typename Transfer::parameters_type;
	using table_type = typename Transfer::template table_type<T>;

	/**
	 * @brief Construct a functor.
	 *
	 * @param plan The plan of the operands.
	 * @param volume The descriptor of the volume operand the program was
	 * made for.
	 * @param volumes The prepared volumes to read the forms from.
	 * @param window The gridding window.
	 * @param parameters The parameters of the transfer.
	 * @param tuning The values that size the scratch.
	 */
	slice_matching_functor(
		slice_matching_layout_plan plan,
		operand_descriptor volume,
		std::shared_ptr<prepared_slice_volumes<T>> volumes,
		const em::gridding_window &window,
		const parameters_type &parameters,
		const slice_matching_tuning &tuning
	);

	/**
	 * @brief Match the slices.
	 *
	 * @tparam Outs Element types of the outputs.
	 * @tparam Ins Element types of the inputs.
	 * @param outputs The outputs.
	 * @param inputs The inputs.
	 * @param input_stamps The stamps of the inputs.
	 * @param pool The pool to spread the call over.
	 */
	template <typename... Outs, typename... Ins>
	void operator()(
		const std::tuple<Outs*...> &outputs,
		const std::tuple<const Ins*...> &inputs,
		std::tuple<>,
		span<const content_stamp> input_stamps,
		thread_pool &pool
	) const;

private:
	template <typename... Ins>
	table_type make_transfer_table(
		const std::tuple<const Ins*...> &inputs,
		const slice_disc &disc,
		const loop_schedule &schedule,
		std::true_type has_input
	) const;

	template <typename... Ins>
	table_type make_transfer_table(
		const std::tuple<const Ins*...> &inputs,
		const slice_disc &disc,
		const loop_schedule &schedule,
		std::false_type has_input
	) const;

	bool spreads_inside(
		std::size_t kept_count,
		std::size_t thread_count
	) const noexcept;

	std::ptrdiff_t find_widest_shell(const T *radial) const;

	slice_matching_layout_plan m_plan;
	operand_descriptor m_volume;
	std::shared_ptr<prepared_slice_volumes<T>> m_volumes;
	slice_extractor<T> m_extractor;
	parameters_type m_parameters;
	slice_matching_tuning m_tuning;
};

} // namespace cpu
} // namespace rexlib

#include "slice_matching_functor.inl"
