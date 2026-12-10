// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/operand_descriptor.hpp>

#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/core/span.hpp>

#include <vector>

namespace rexlib
{

class memory_resource;
class operation;

/**
 * @brief Operands that the signature of an operation admits.
 *
 * Only running the signature makes one, so a value of this class is the
 * proof that its operands were checked: a program is built from it alone,
 * and no backend checks arguments again. The arguments are a property of the
 * operation, not of a backend, so every backend rejects the same ones with
 * the same error.
 *
 * The value remembers which operation admitted it, by identity only; it
 * does not keep the operation alive.
 */
class admitted_operands
{
public:
	/**
	 * @brief Admit operands whose descriptors are all known.
	 *
	 * @param operation The operation whose signature decides.
	 * @param output_descriptors The output operands.
	 * @param input_descriptors The input operands.
	 * @return admitted_operands The operands, as given.
	 *
	 * @throws std::invalid_argument When the number of operands is not the
	 * operation's, or when the signature does not admit them.
	 * @throws std::out_of_range When the signature names an axis beyond the
	 * rank of the operands.
	 */
	REXLIB_API
	static admitted_operands admit(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	);

	/**
	 * @brief Admit inputs and the outputs supplied so far, and deduce the
	 * others from the inputs.
	 *
	 * A deduced output is contiguous, with the shape and data type the
	 * signature deduces, in @p deduced_output_resource. When an output is
	 * supplied, the signature also decides whether it is admissible.
	 *
	 * @param operation The operation whose signature decides.
	 * @param supplied_outputs One entry per output: the descriptor of the
	 * output supplied, or null for an output to deduce.
	 * @param input_descriptors The input operands.
	 * @param deduced_output_resource The memory a deduced output is to be
	 * allocated from.
	 * @return admitted_operands The supplied operands and the deduced ones.
	 *
	 * @throws std::invalid_argument When the number of operands is not the
	 * operation's, when the signature does not admit them, or when the
	 * inputs do not determine the data type of an output to deduce.
	 * @throws std::out_of_range When the signature names an axis beyond the
	 * rank of the operands.
	 */
	REXLIB_API
	static admitted_operands deduce(
		const operation &operation,
		span<const operand_descriptor* const> supplied_outputs,
		span<const operand_descriptor> input_descriptors,
		const memory_resource *deduced_output_resource
	);

	/**
	 * @brief Get the output operands.
	 *
	 * @return span<const operand_descriptor> One descriptor per output.
	 */
	REXLIB_API
	span<const operand_descriptor> get_outputs() const noexcept;

	/**
	 * @brief Get the input operands.
	 *
	 * @return span<const operand_descriptor> One descriptor per input.
	 */
	REXLIB_API
	span<const operand_descriptor> get_inputs() const noexcept;

	/**
	 * @brief Tell whether an operation is the one that admitted the operands.
	 *
	 * @param operation The operation.
	 * @return bool True when @p operation is the very object that admitted
	 * them; another instance of the same operation is not.
	 */
	REXLIB_API
	bool is_admitted_by(const operation &operation) const noexcept;

private:
	const operation *m_operation;
	REXLIB_STD_MEMBER_INTERFACE
	std::vector<operand_descriptor> m_outputs;
	REXLIB_STD_MEMBER_INTERFACE
	std::vector<operand_descriptor> m_inputs;

	admitted_operands(
		const operation &operation,
		std::vector<operand_descriptor> outputs,
		std::vector<operand_descriptor> inputs
	) noexcept;
};

} // namespace rexlib
