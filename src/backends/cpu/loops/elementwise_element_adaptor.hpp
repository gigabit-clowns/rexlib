// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/platform/attributes.hpp>

#include <cstddef>
#include <tuple>
#include <utility>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Runs an element kernel over a run of elements.
 *
 * It is the kernel @ref run_elementwise_vector_loop takes, made from one
 * that computes a single element: it invokes the element kernel once per
 * element of the run, with the pointer to that element of each operand and
 * then, when it is handed an index run, the index of the element.
 *
 * @tparam Kernel The element kernel, invoked with one pointer per operand.
 *
 * @see run_elementwise_vector_loop
 * @see run_elementwise_loop
 */
template <typename Kernel>
class elementwise_element_adaptor
{
public:
	/**
	 * @brief Wrap a value-initialized element kernel.
	 */
	elementwise_element_adaptor() = default;

	/**
	 * @brief Wrap an element kernel.
	 *
	 * @param kernel The kernel to adapt.
	 */
	explicit elementwise_element_adaptor(Kernel kernel);

	/**
	 * @brief Invoke the element kernel for every element of a run.
	 *
	 * @tparam Pointers CV-qualified operand pointers.
	 * @tparam Strides The resolved stride of each operand: a stride tag or
	 * a `std::ptrdiff_t`.
	 * @param pointers The pointer of each operand at the first element.
	 * @param strides How far one element moves each operand.
	 * @param count The number of elements of the run.
	 */
	template <typename... Pointers, typename... Strides>
	void operator()(
		const std::tuple<Pointers...> &pointers,
		const std::tuple<Strides...> &strides,
		std::size_t count
	) const;

	/**
	 * @brief Invoke the element kernel for every element of a run, with the
	 * index of the element.
	 *
	 * @tparam Pointers CV-qualified operand pointers.
	 * @tparam Strides The resolved stride of each operand: a stride tag or
	 * a `std::ptrdiff_t`.
	 * @tparam IndexRun The index run of a linear or a multidimensional
	 * index.
	 * @param pointers The pointer of each operand at the first element.
	 * @param strides How far one element moves each operand.
	 * @param count The number of elements of the run.
	 * @param index_run The index run placed at the first element.
	 */
	template <typename... Pointers, typename... Strides, typename IndexRun>
	void operator()(
		const std::tuple<Pointers...> &pointers,
		const std::tuple<Strides...> &strides,
		std::size_t count,
		const IndexRun &index_run
	) const;

private:
	template <
		typename... Pointers,
		typename... Strides,
		typename IndexRun,
		std::size_t... Is
	>
	void run(
		const std::tuple<Pointers...> &pointers,
		const std::tuple<Strides...> &strides,
		std::size_t count,
		const IndexRun &index_run,
		std::index_sequence<Is...> operand_indices
	) const;

	REXLIB_NO_UNIQUE_ADDRESS Kernel m_kernel;
};

/**
 * @brief Wrap an element kernel, deducing its type.
 *
 * @tparam Kernel The element kernel.
 * @param kernel The kernel to adapt.
 * @return elementwise_element_adaptor<Kernel> The adapted kernel.
 */
template <typename Kernel>
elementwise_element_adaptor<Kernel>
make_elementwise_element_adaptor(Kernel kernel);

} // namespace cpu
} // namespace rexlib

#include "elementwise_element_adaptor.inl"
