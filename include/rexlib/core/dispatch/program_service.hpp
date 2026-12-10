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


class admitted_operands;
class operation;
class operand_descriptor;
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
	 * throw unsupported_operation_error for these operands once admitted.
	 * The operands are not checked against the signature of the operation:
	 * that is admitted_operands' part, whatever this answers. Nothing is
	 * built.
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
	 * @brief Build an executable operation program for a given launch
	 * configuration.
	 *
	 * The operands come admitted by the signature of the operation, so a
	 * builder only ever builds for operands the operation admits, and every
	 * backend rejects the same arguments with the same error.
	 *
	 * @param operation The operation for which the program is built.
	 * @param operands The operands, admitted by @p operation.
	 * @param queue The command queue where the built program is
	 * intended to be used.
	 * @param cache Optional cache for backend-private resources, forwarded
	 * to the selected builder.
	 * @return std::shared_ptr<program> The executable program suited
	 * for the requested operation and operand descriptors.
	 * @throws std::invalid_argument When @p operands were admitted by
	 * another operation, another instance of the same one included.
	 * @throws unsupported_operation_error If no registered builder supports
	 * the operation with these operands on this queue, that is, if
	 * is_supported() is false for them.
	 */
	std::shared_ptr<program> build(
		const operation &operation,
		const admitted_operands &operands,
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
