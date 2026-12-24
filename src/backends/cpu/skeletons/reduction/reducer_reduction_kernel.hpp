// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/platform/constexpr.hpp>
#include <rexlib/core/platform/cpp_attributes.hpp>

#include <backends/cpu/numerical/load_store.hpp>

#include <cstddef>
#include <utility>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Reduction kernel made from a portable reducer.
 *
 * Holds one accumulator, of the type the reducer names for the types the
 * output and the input are computed in. The first element of a run enters
 * through the reducer's `lift`, and each one after it through
 * `portable::accumulate`: the reducer's `accumulate` where it has one, the
 * `merge` of the element's `lift` otherwise. So the reducer alone
 * decides what a reduction computes, and the loops of the CPU decide in
 * which grouping and order. A reduction over several inputs, such as
 * `vecdot`, hands the reducer one element of each, in the order of the
 * inputs.
 *
 * Built with @ref linear_index_tag, the loops hand `seed` and `combine` the
 * linear index of the element within the reduced space after it, which
 * goes on to the reducer as `std::int64_t`, as a reducer that depends on
 * where an element lies, such as `portable::argmin_reducer`, takes it.
 *
 * A program derives its kernel from this in an anonymous namespace of its
 * own: over a type that several files share, gcc stops inlining the loops.
 * A kernel whose reducer adds an element otherwise than its `merge` would
 * declares `reassociable_fold` false, so that its runs are folded serially,
 * unless what it is wrapped in folds the runs itself, as
 * @ref exponential_sum_run_kernel does.
 *
 * @tparam Reducer The portable reducer, as `portable::sum_reducer`. Must be
 * default constructible.
 */
template <typename Reducer>
class reducer_reduction_kernel
{
public:
	/**
	 * @brief The fold may be dealt out over lanes.
	 *
	 * A reducer's `merge` is associative and commutative, so a run may be
	 * folded in any grouping and order. What it costs is exactness: a fold
	 * over inexact arithmetic stops being bit for bit what a single
	 * accumulator arrives at, the trade the threaded fold split already
	 * makes.
	 */
	static REXLIB_CONST_CONSTEXPR bool reassociable_fold = true;

	/**
	 * @brief A single accumulator, of the type the reducer names.
	 *
	 * @tparam Outputs type_list of the output element types.
	 * @tparam Inputs type_list of the input element types.
	 */
	template <typename Outputs, typename Inputs>
	struct accumulators
	{
		using type = type_list<
			typename Reducer::template accumulator_type<
				typename element_compute_type<
					typename type_list_element<0, Outputs>::type
				>::type,
				typename element_compute_type<
					typename type_list_element<0, Inputs>::type
				>::type
			>
		>;
	};

	template <typename Accumulator, typename... Ts>
	void seed(Accumulator &accumulator, const Ts *...values) const noexcept;

	template <typename Accumulator, typename... Ts>
	void combine(
		Accumulator &accumulator,
		const Ts *...values
	) const noexcept;

	template <typename Accumulator, typename T>
	void seed(
		Accumulator &accumulator,
		const T *value,
		std::size_t index
	) const noexcept;

	template <typename Accumulator, typename T>
	void combine(
		Accumulator &accumulator,
		const T *value,
		std::size_t index
	) const noexcept;

	template <typename Accumulator>
	void merge(
		Accumulator &accumulator,
		const Accumulator &other
	) const noexcept;

	template <typename U, typename Accumulator>
	void finalize(
		U *result,
		const Accumulator &accumulator,
		std::size_t count
	) const noexcept;

	/**
	 * @brief Set the accumulator of no elements, when the reducer has one.
	 *
	 * The return type is spelled in terms of the reducer's own identity so
	 * that this member disappears for a reducer without one, and a
	 * reduction over no elements is then rejected at the one place that
	 * can tell the difference.
	 */
	template <typename Accumulator, typename R = Reducer>
	auto identity(Accumulator &accumulator) const noexcept
		-> decltype(
			static_cast<void>(
				std::declval<const R&>().template identity<Accumulator>()
			)
		);

private:
	REXLIB_NO_UNIQUE_ADDRESS Reducer m_reducer;
};

} // namespace cpu
} // namespace rexlib

#include "reducer_reduction_kernel.inl"
