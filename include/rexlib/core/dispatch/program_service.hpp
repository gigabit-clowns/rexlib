// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../platform/dynamic_shared_object.h"
#include "../service.hpp"
#include "../numerical/numerical_type.hpp"
#include "../span.hpp"

#include <memory>

namespace rexlib
{

class program;
class command_queue;


class operation;
class operand_descriptor;
class output_placement;
class program_builder;
class program_cache;

/**
 * @brief Centralizes all known instances of operation program builders.
 *
 * The operation program builders are cataloged by their intended operation such
 * that it allows fast retrieval.
 */
class REXLIB_API program_service
	: public service
{
public:
	program_service() noexcept;
	program_service(const program_service &other) = delete;
	program_service(program_service &&other) = delete;
	~program_service() override;

	program_service&
	operator=(const program_service &other) = delete;
	program_service&
	operator=(program_service &&other) = delete;

	/**
	 * @brief Register a new operation program builder.
	 *
	 * @param builder The builder to be registered.
	 * @return true The operation program builder was successfully registered.
	 * @return false The operation program builder could not be registered.
	 */
	bool register_builder(
		std::unique_ptr<program_builder> builder
	);

	/**
	 * @brief Tell whether a program can be built for a launch configuration.
	 *
	 * True when a registered builder for the operation supports these
	 * operand descriptors on this queue, that is, when build() would not
	 * throw unsupported_operation_error for these operands once the
	 * signature of the operation admits them. The operands are not checked
	 * against the signature: build() does that before it asks a builder,
	 * whatever this answers. Nothing is built.
	 *
	 * @param operation The operation for which the program would be built.
	 * @param output_descriptors The output operand descriptors involved in the
	 * operation.
	 * @param input_descriptors The input operand descriptors involved in the
	 * operation.
	 * @param queue The command queue where the program would be used.
	 * @return bool True if a program can be built for this configuration.
	 */
	bool is_supported(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		command_queue &queue
	) const;

	/**
	 * @brief Build an executable operation program for operands that are
	 * all known.
	 *
	 * The signature of the operation decides on the operands first, so a
	 * builder only ever builds for operands the operation admits, and every
	 * backend rejects the same arguments with the same error.
	 *
	 * @param operation The operation for which the program is built.
	 * @param output_descriptors The output operand descriptors.
	 * @param input_descriptors The input operand descriptors.
	 * @param queue The command queue where the built program is
	 * intended to be used.
	 * @param cache Optional cache for backend-private resources, forwarded
	 * to the selected builder.
	 * @return std::shared_ptr<program> The executable program suited
	 * for the requested operation and operand descriptors.
	 * @throws std::invalid_argument When the number of operands is not the
	 * operation's, or when its signature does not admit them.
	 * @throws std::out_of_range When the signature names an axis beyond the
	 * rank of the operands.
	 * @throws unsupported_operation_error If no registered builder supports
	 * the operation with these operands on this queue, that is, if
	 * is_supported() is false for them.
	 */
	std::shared_ptr<program> build(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		command_queue &queue,
		program_cache *cache = nullptr
	) const;

	/**
	 * @brief Build an executable operation program, deducing the outputs
	 * that are not supplied.
	 *
	 * The signature of the operation runs once, as resolve_operands()
	 * describes: it deduces the outputs not supplied and decides on those
	 * that were. @p placement then lays out each deduced output, and a
	 * builder builds for the result. A builder only ever builds for
	 * operands the operation admits, and every backend rejects the same
	 * arguments with the same error.
	 *
	 * @param operation The operation for which the program is built.
	 * @param supplied_outputs One entry per output: the descriptor of the
	 * output supplied, or null for an output to deduce.
	 * @param input_descriptors The input operand descriptors.
	 * @param placement Where and how a deduced output is laid out.
	 * @param output_descriptors Output buffer, one entry per output: the
	 * output as supplied, or as placed.
	 * @param queue The command queue where the built program is
	 * intended to be used.
	 * @param cache Optional cache for backend-private resources, forwarded
	 * to the selected builder.
	 * @return std::shared_ptr<program> The executable program suited
	 * for the requested operation and @p output_descriptors.
	 *
	 * @pre @p output_descriptors has as many entries as
	 * @p supplied_outputs.
	 * @throws std::invalid_argument When the number of operands is not the
	 * operation's, when its signature does not admit them, or when the
	 * inputs do not determine the data type of an output to deduce.
	 * @throws std::out_of_range When the signature names an axis beyond the
	 * rank of the operands.
	 * @throws unsupported_operation_error If no registered builder supports
	 * the operation with these operands on this queue.
	 */
	std::shared_ptr<program> build(
		const operation &operation,
		span<const operand_descriptor* const> supplied_outputs,
		span<const operand_descriptor> input_descriptors,
		const output_placement &placement,
		span<operand_descriptor> output_descriptors,
		command_queue &queue,
		program_cache *cache = nullptr
	) const;

private:
	class implementation;
	REXLIB_STD_MEMBER_INTERFACE
	std::unique_ptr<implementation> m_implementation;

	implementation& create_if_null();
	const implementation& get_implementation() const noexcept;
};

} // namespace rexlib
