// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "accumulator_buffers.hpp"
#include "reduction_kernel_traits.hpp"
#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/platform/constexpr.hpp>

#include <array>
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace rexlib
{
namespace cpu
{
namespace detail
{

/**
 * @brief The accumulators of one strip of consecutive outputs.
 *
 * Everything a kernel does to accumulators lives here: seeding them, folding
 * elements into them, merging another thread's into them, and finishing them
 * into outputs. It knows nothing of how either space is traversed; it is
 * handed pointers and an index run already placed and told how many elements
 * follow.
 *
 * A strip is at most @ref capacity outputs wide, which is what keeps the
 * accumulators in cache while the elements feeding them stream past.
 */
template <
	typename Kernel,
	typename Outputs,
	typename Inputs,
	typename KeptStrides,
	typename ReducedStrides
>
class reduction_accumulators;

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
class reduction_accumulators<
	Kernel,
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
	using output_stride_array = std::array<std::ptrdiff_t, sizeof...(Outs)>;

	using accumulator_types = typename Kernel::template accumulators<
		type_list<Outs...>,
		type_list<Ins...>
	>::type;

	static_assert(
		type_list_size<accumulator_types>::value > 0,
		"A reduction kernel must declare at least one accumulator."
	);

	static REXLIB_CONST_CONSTEXPR std::size_t capacity =
		reduction_tile_size<accumulator_types>::value;

	using partial_buffers =
		typename accumulator_buffers<accumulator_types>::type;

	reduction_accumulators(
		const Kernel &kernel,
		const kept_strides &kept_inner_strides,
		const reduced_strides &reduced_inner_strides,
		const output_stride_array &output_strides,
		std::size_t reduction_count
	);

	/**
	 * @brief Start every accumulator from the element it is pointed at.
	 *
	 * Seeding from an element, rather than from an identity, is what lets a
	 * fold with no neutral element be expressed the same way as one that has.
	 *
	 * @param inputs Operand pointers at the element.
	 * @param width How many outputs the strip covers.
	 * @param index_run The index run placed at the element.
	 */
	template <typename IndexRun>
	void seed(
		const input_pointers &inputs,
		std::size_t width,
		const IndexRun &index_run
	);

	/**
	 * @brief Fold a run of consecutive elements into every accumulator.
	 *
	 * @param inputs Operand pointers at the first element of the run.
	 * @param width How many outputs the strip covers.
	 * @param count How many elements the run holds.
	 * @param index_run The index run placed at the first element of the run.
	 */
	template <typename IndexRun>
	void combine(
		const input_pointers &inputs,
		std::size_t width,
		std::size_t count,
		const IndexRun &index_run
	);

	/**
	 * @brief How much of the reduced space to hand over at once.
	 *
	 * A run handed over whole is walked block by block, each block folding
	 * the length of it before the next one starts. That is what keeps a
	 * block's accumulators in registers, and it is also what turns the read
	 * of the input from one stretch of a strip into a walk of a block's
	 * width, which is only cheap while the rows a block re-walks stay in
	 * cache. Bounding the run bounds what one pass spans.
	 *
	 * Unbounded in the other orientation, where a run is folded into a single
	 * accumulator and the longer it is the less the lanes cost to set up.
	 *
	 * @param width How many outputs the strip covers.
	 * @return std::size_t The longest run worth handing over. Never zero.
	 */
	static std::size_t preferred_run_length(std::size_t width) noexcept;

	/**
	 * @brief Start every accumulator from the kernel's neutral element.
	 *
	 * Only reachable for a reduction over no elements at all.
	 *
	 * @pre The kernel has an identity. An operation without one has no
	 * answer for an empty reduction, and its rule admits none.
	 */
	void set_identity(std::size_t width);

	/**
	 * @brief Write every accumulator out as the output it answers.
	 */
	void finalize(const output_pointers &outputs, std::size_t width);

	/**
	 * @brief Copy this strip's accumulators into a chunk's partials.
	 */
	void save(
		partial_buffers &buffers,
		std::size_t slot,
		std::size_t width
	) const;

	/**
	 * @brief Fold every chunk's partials for this strip into it.
	 *
	 * Ascending in the chunk index, never in the order the chunks happened to
	 * finish, so that a merge keeping the earlier of two equally good answers
	 * keeps the one a single thread would have kept.
	 *
	 * @param buffers The partials every chunk left.
	 * @param slot Where this strip sits within one chunk's partials.
	 * @param stride How far apart consecutive chunks sit.
	 * @param chunk_count How many chunks left partials.
	 * @param width How many outputs the strip covers.
	 */
	void merge_all(
		const partial_buffers &buffers,
		std::size_t slot,
		std::size_t stride,
		std::size_t chunk_count,
		std::size_t width
	);

private:
	using accumulator_indices = std::make_index_sequence<
		type_list_size<accumulator_types>::value
	>;
	using input_indices = std::index_sequence_for<Ins...>;
	using output_indices = std::index_sequence_for<Outs...>;
	using identity_available =
		typename has_reduction_identity<Kernel, accumulator_types>::type;

	// Whether the strip belongs outside the fold, which it does when the axis
	// being folded is the contiguous one and the surviving axis is not. The
	// first input decides: the others rarely disagree, and none of them is
	// read more often than it.
	using strip_outermost = std::integral_constant<
		bool,
		std::is_same<
			typename std::tuple_element<0, reduced_strides>::type,
			contiguous_stride_tag
		>::value &&
		!std::is_same<
			typename std::tuple_element<0, kept_strides>::type,
			contiguous_stride_tag
		>::value
	>;

	static std::size_t preferred_run_length(
		std::size_t,
		std::true_type
	) noexcept;

	static std::size_t preferred_run_length(
		std::size_t width,
		std::false_type
	) noexcept;

	template <typename IndexRun, std::size_t... As, std::size_t... Is>
	void seed(
		const input_pointers &inputs,
		std::size_t width,
		const IndexRun &index_run,
		std::index_sequence<As...>,
		std::index_sequence<Is...>
	);

	/**
	 * @brief Fold a run with the strip outside it.
	 *
	 * Taken when the axis being folded is the contiguous one. Each output's
	 * run is then read as the contiguous stream it is, into an accumulator
	 * that stays put for the whole of it, which is what `combine_run` is
	 * shaped for. Keeping the strip inside here would turn that stream into a
	 * gather one strip apart, which costs an order of magnitude.
	 */
	template <typename IndexRun, std::size_t... As>
	void combine(
		const input_pointers &inputs,
		std::size_t width,
		std::size_t count,
		const IndexRun &index_run,
		std::true_type,
		std::index_sequence<As...>
	);

	/**
	 * @brief Fold a run with the strip inside it.
	 *
	 * Taken when the surviving axis is the contiguous one. Consecutive
	 * outputs and the elements feeding them are then both walked
	 * contiguously, which is what `combine_strip` is shaped for: one element
	 * of the reduced space into every accumulator of the strip, the two walks
	 * running side by side.
	 */
	template <typename IndexRun, std::size_t... As>
	void combine(
		const input_pointers &inputs,
		std::size_t width,
		std::size_t count,
		const IndexRun &index_run,
		std::false_type,
		std::index_sequence<As...>
	);

	void set_identity(std::size_t width, std::true_type);

	void set_identity(std::size_t, std::false_type) const;

	template <std::size_t... As>
	void set_identity(std::size_t width, std::index_sequence<As...>);

	template <std::size_t... As, std::size_t... Os>
	void finalize(
		const output_pointers &outputs,
		std::size_t width,
		std::index_sequence<As...>,
		std::index_sequence<Os...>
	);

	template <std::size_t... As>
	void save(
		partial_buffers &buffers,
		std::size_t slot,
		std::size_t width,
		std::index_sequence<As...>
	) const;

	template <std::size_t... As>
	void merge_all(
		const partial_buffers &buffers,
		std::size_t slot,
		std::size_t stride,
		std::size_t chunk_count,
		std::size_t width,
		std::index_sequence<As...>
	);

	using tiles_type =
		typename accumulator_tiles<accumulator_types, capacity>::type;

	// NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members)
	const Kernel &m_kernel;
	kept_strides m_kept_strides;
	reduced_strides m_reduced_strides;
	output_stride_array m_output_strides;
	std::size_t m_reduction_count;
	tiles_type m_tiles;
};

} // namespace detail
} // namespace cpu
} // namespace rexlib

#include "reduction_accumulators.inl"
