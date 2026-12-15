// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volumes.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_extraction_kernel.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/content_stamp.hpp>
#include <rexlib/core/span.hpp>

#include <complex>
#include <memory>
#include <tuple>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Extracts the slices of a batch from the prepared forms of the
 * volumes.
 *
 * It is the functor of a functor_program. A call reads the prepared forms
 * of the volumes under the stamp the command gives the volume operand,
 * filled if they do not hold it, then drives a batch loop over the plan
 * and extracts each slice from the form of its volume. A call with no
 * slice prepares nothing.
 *
 * @tparam T The real type of the operands.
 *
 * @see em::extract_slices_operation
 */
template <typename T>
class slice_extraction_functor
{
public:
	using complex_type = std::complex<T>;

	/**
	 * @brief Construct the functor of a program.
	 *
	 * @param kernel The kernel extracting one slice.
	 * @param plan The planned iteration.
	 * @param volume The descriptor of the volume operand the program was
	 * made for.
	 * @param volumes The prepared volumes to read the forms from.
	 */
	slice_extraction_functor(
		slice_extraction_kernel<T> kernel,
		batched_core_layout_plan plan,
		operand_descriptor volume,
		std::shared_ptr<prepared_slice_volumes<T>> volumes
	);

	/**
	 * @brief Extract the slices.
	 *
	 * @param outputs The slices.
	 * @param inputs The volumes, the transforms and the radial weights.
	 * @param input_stamps The stamps of the inputs.
	 * @param pool The pool to spread the call over.
	 */
	void operator()(
		std::tuple<complex_type*> outputs,
		std::tuple<const complex_type*, const T*, const T*> inputs,
		std::tuple<>,
		span<const content_stamp> input_stamps,
		thread_pool &pool
	) const;

private:
	slice_extraction_kernel<T> m_kernel;
	batched_core_layout_plan m_plan;
	operand_descriptor m_volume;
	std::shared_ptr<prepared_slice_volumes<T>> m_volumes;
};

} // namespace cpu
} // namespace rexlib

#include "slice_extraction_functor.inl"
