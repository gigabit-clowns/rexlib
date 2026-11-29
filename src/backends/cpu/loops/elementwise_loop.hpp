// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/layout/joint_layout.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

class loop_schedule;

/**
 * @brief Apply an inner loop to every 1D vector of a multidimensional layout.
 *
 * Iterates over the outer dimensions of the layout, invoking the inner loop
 * once per 1D vector (the innermost dimension of the layout). On each
 * invocation the operand pointers are advanced to the start of the current
 * vector and the number of elements in it is provided; per-element strides
 * within the vector are left for the inner loop to handle.
 *
 * @tparam InnerLoop Functor to be dispatched for 1D vectors. Must have a
 * signature accepting `(Pointers... operands, std::size_t count)`.
 * @tparam Pointers CV-qualified pointers. There must be one per operand in the
 * layout.
 * @param inner_loop The functor to be invoked for each 1D vector.
 * @param layout Access layout used for iterating over the operands.
 * @param pointers The base pointer of each operand.
 *
 * @see run_elementwise_vector_loop
 * @see run_elementwise_loop
 */
template <typename InnerLoop, typename... Pointers>
void run_elementwise_outer_loop(
	InnerLoop &&inner_loop,
	const joint_layout &layout,
	Pointers... pointers
);

/**
 * @brief Apply an inner loop to part of a multidimensional layout.
 *
 * As @ref run_elementwise_outer_loop, but walking only the elements in
 * `[begin, end)` of the layout's iteration space, counted the way the
 * traversal counts them. Two calls covering a range between them visit
 * exactly what one call over the whole of it visits, in the same order per
 * element, which is what lets an elementwise loop be shared out over threads.
 *
 * The range does not have to fall on the boundaries of the innermost axis. A
 * range starting or ending inside a vector simply hands the inner loop a
 * shorter one, beginning where it begins: the count says how many elements
 * there are, never that they start an axis.
 *
 * @tparam InnerLoop Functor to be dispatched for 1D vectors. Must have a
 * signature accepting `(Pointers... operands, std::size_t count)`.
 * @tparam Pointers CV-qualified pointers. There must be one per operand in
 * the layout.
 * @param inner_loop The functor to be invoked for each 1D vector.
 * @param layout Access layout used for iterating over the operands.
 * @param begin First element of the iteration space to visit.
 * @param end Past-the-end element of the iteration space to visit. Must not
 * exceed the number of elements the layout holds.
 * @param pointers The base pointer of each operand.
 *
 * @see run_elementwise_outer_loop
 */
template <typename InnerLoop, typename... Pointers>
void run_elementwise_outer_loop_range(
	const InnerLoop &inner_loop,
	const joint_layout &layout,
	std::size_t begin,
	std::size_t end,
	Pointers... pointers
);

/**
 * @brief Run an elementwise loop over a layout at 1D-vector granularity.
 *
 * Composes @ref dispatch_inner_loop_strides and
 * @ref run_elementwise_outer_loop: the inner stride of each operand is
 * resolved to a stride tag once, and then the outer dimensions of @p layout
 * are iterated, invoking @p kernel once per 1D vector. This is the flat
 * building block shared by the CPU elementwise program builders.
 *
 * @p kernel computes a whole 1D vector at a time, with its strides
 * statically resolved. For a kernel that computes one element, use
 * @ref run_elementwise_loop, which builds on this function.
 *
 * The kernel is invoked as:
 * @code
 * kernel(pointers, strides, count)
 * kernel(pointers, strides, count, index_run)
 * @endcode
 * `pointers` is a `std::tuple` of the operand pointers at the start of the
 * vector. `strides` is a `std::tuple` of the resolved inner strides, one per
 * operand in the order of `pointers`: each is a `contiguous_stride_tag`, a
 * `broadcasting_stride_tag` or a run time `std::ptrdiff_t`. `count` is the
 * number of elements in the vector.
 *
 * `index_run` is handed over unless @p indexing is @ref no_index_tag. It is
 * at the first element of the vector, and `index_run.advanced(i)` at its
 * element `i`. It is a `linear_index_run<Stride>` for @ref linear_index_tag,
 * its stride resolved to `contiguous_stride_tag` when it is one and left as
 * a run time `std::ptrdiff_t` otherwise, and a @ref multidimensional_index
 * for @ref multidimensional_index_tag. The layout then also holds the index
 * operands @ref add_index_operands adds for @p indexing, after the operands
 * @p pointers point into.
 *
 * The iteration space is cut into contiguous ranges, each walked by
 * @ref run_elementwise_outer_loop_range on one of the threads of
 * @p schedule. Every element is visited exactly once. The kernel sees the
 * vectors it would see serially, except that one falling across the boundary
 * of two ranges reaches it as two shorter ones. The index of a vector does
 * not depend on the split. A default constructed schedule runs the loop on
 * the calling thread.
 *
 * The kernel is invoked concurrently on one and the same object, so any
 * state a range needs to itself has to be created inside it.
 *
 * The stride dispatch happens once per range, not once per loop. That keeps
 * the body of the schedule from being instantiated once per stride
 * combination.
 *
 * @tparam Kernel Functor invoked per 1D vector.
 * @tparam Indexing One of @ref no_index_tag, @ref linear_index_tag and
 * @ref multidimensional_index_tag.
 * @tparam Pointers CV-qualified operand pointers, one per operand.
 * @param kernel The functor to be invoked for each 1D vector.
 * @param layout Access layout used for the stride dispatch and for iterating
 * over the operands. Its operands are the ones @p pointers point into,
 * followed by the index operands of @p indexing.
 * @param indexing The index to hand the kernel.
 * @param schedule The threads to spread the loop over, and the smallest
 * slice worth handing to one of them.
 * @param pointers The base pointer of each operand.
 *
 * @warning Inherits the stride specialization cost of
 * @ref dispatch_inner_loop_strides: @p kernel is instantiated for up to
 * `3^N` stride combinations, where `N` is the number of operands. A linear
 * index doubles them.
 *
 * @see dispatch_inner_loop_strides
 * @see run_elementwise_outer_loop
 * @see run_elementwise_loop
 * @see add_index_operands
 * @see loop_schedule
 */
template <typename Kernel, typename Indexing, typename... Pointers>
void run_elementwise_vector_loop(
	const Kernel &kernel,
	const joint_layout &layout,
	Indexing indexing,
	const loop_schedule &schedule,
	Pointers... pointers
);

/**
 * @brief Run an elementwise loop over a layout, applying an operation once
 * per element.
 *
 * @ref run_elementwise_vector_loop with @p op wrapped in an
 * @ref elementwise_element_adaptor: the traversal, the stride dispatch, the
 * index and the split over threads are the same, and the operation computes
 * one element instead of a whole vector.
 *
 * For each element, @p op is invoked with one pointer per operand, in the
 * order of @p pointers:
 * @code
 * op(current0, current1, ...)
 * op(current0, current1, ..., index)
 * @endcode
 * `currentK` points to the element of operand `K` for the current
 * iteration. The pointers keep the cv-qualification of each operand, mutable
 * for outputs and `const` for inputs, so @p op decides which operands it
 * writes to. The loop draws no distinction between inputs and outputs.
 *
 * `index` is handed over unless @p indexing is @ref no_index_tag. It is the
 * linear index of the element as a `std::size_t` for @ref linear_index_tag,
 * and its @ref multidimensional_index for @ref multidimensional_index_tag.
 *
 * The loop over the elements of a vector is specialized on the resolved
 * strides. Strides known statically, contiguous or broadcasting, vectorize.
 * Only run time strides fall back to scalar code.
 *
 * Each element is written by exactly one thread, so an elementwise
 * operation needs nothing of its own to be safe here. @p op is invoked
 * concurrently on one and the same object.
 *
 * @tparam Op Operation invoked once per element. May be stateful.
 * @tparam Indexing One of @ref no_index_tag, @ref linear_index_tag and
 * @ref multidimensional_index_tag.
 * @tparam Pointers CV-qualified operand pointers, one per operand.
 * @param op The operation to be applied to every element.
 * @param layout Access layout used for the stride dispatch and for iterating
 * over the operands. Its operands are the ones @p pointers point into,
 * followed by the index operands of @p indexing.
 * @param indexing The index to hand the operation.
 * @param schedule The threads to spread the loop over, and the smallest
 * slice worth handing to one of them.
 * @param pointers The base pointer of each operand.
 *
 * @see run_elementwise_vector_loop
 * @see elementwise_element_adaptor
 */
template <typename Op, typename Indexing, typename... Pointers>
void run_elementwise_loop(
	const Op &op,
	const joint_layout &layout,
	Indexing indexing,
	const loop_schedule &schedule,
	Pointers... pointers
);

} // namespace cpu
} // namespace rexlib

#include "elementwise_loop.inl"
