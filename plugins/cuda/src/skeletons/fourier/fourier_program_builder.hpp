// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "fourier_plan.hpp"

#include "../../dispatch/cuda_program_builder.hpp"

#include <rexlib/core/backend_priority.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/span.hpp>

#include <memory>

namespace rexlib
{

class command_queue;
class operation;
class program;
class program_cache;

namespace cuda
{

/**
 * @brief Builds the programs of an operation that transforms one operand
 * into another along the axes it names.
 *
 * It plans with @ref fourier_plan, has the algorithm prepare the batch of
 * transforms the plan describes, which the program cache keeps when there
 * is one, and scales by the factor the operation's convention gives for the
 * direction and the number of samples. A transform along more than
 * @ref fourier_transform_geometry::max_rank axes is not supported.
 *
 * An output may be its input, element for element; operands that overlap in
 * any other way give undefined results, as on the CPU.
 *
 * @tparam Op The operation. It has one output and one input, its shape rule
 * names the transformed axes, and it gives its convention through
 * `get_normalization()`.
 * @tparam Transform The transform, such as
 * @ref forward_complex_fourier_transform or
 * @ref real_to_complex_fourier_transform. Its `fft_type` is the algorithm,
 * whose `supports` predicate says which element types this builder accepts,
 * and its `get_kind()` the domain of each operand.
 */
template <typename Op, typename Transform>
class fourier_program_builder final
	: public rule_program_builder<
		fourier_program_builder<Op, Transform>,
		cuda_program_builder,
		Op,
		Transform::fft_type::template supports
	>
{
public:
	static_assert(
		Op::output_operand_count == 1 && Op::input_operand_count == 1,
		"A Fourier transform has one output and one input."
	);

	fourier_program_builder() = default;

	/**
	 * @brief Tell how suitable this builder is.
	 *
	 * As the base says, unless the operation names more axes than a
	 * transform has.
	 */
	backend_priority get_suitability(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		command_queue &queue
	) const override;

	/**
	 * @brief Plan the transform over the operands.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The descriptors of the outputs.
	 * @param input_descriptors The descriptors of the inputs.
	 * @return fourier_plan The plan.
	 */
	fourier_plan make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program for the element types of the operands.
	 *
	 * @tparam Out The element type of the output.
	 * @tparam In The element type of the input.
	 * @param operation The operation.
	 * @param plan The plan, moved from.
	 * @param output_element_types The element types of the outputs.
	 * @param input_element_types The element types of the inputs.
	 * @param queue The queue the program is built for. Its device runs the
	 * transforms.
	 * @param cache Where the algorithm keeps what it prepares. May be null.
	 * @return std::shared_ptr<program> The program.
	 * @throws std::bad_alloc If the device has no memory for the plan of
	 * the transforms.
	 * @throws std::logic_error If there is no copy or scaling for the
	 * element types.
	 */
	template <typename Out, typename In>
	std::shared_ptr<program> make_program(
		const Op &operation,
		fourier_plan &plan,
		type_list<Out> output_element_types,
		type_list<In> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;

private:
	using base_type = rule_program_builder<
		fourier_program_builder<Op, Transform>,
		cuda_program_builder,
		Op,
		Transform::fft_type::template supports
	>;
};

} // namespace cuda
} // namespace rexlib

#include "fourier_program_builder.inl"
