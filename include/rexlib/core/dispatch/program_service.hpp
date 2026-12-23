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
	 * throw unsupported_operation_error. The arguments of the operation are
	 * not checked: build() may still reject them, as it documents. Nothing is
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
	 * The signature of the operation decides on the operands before any
	 * builder is asked, so arguments it does not accept are rejected with
	 * the same error whichever backends are registered.
	 *
	 * @param operation The operation for which the program is built.
	 * @param output_descriptors The output operand descriptors involved in the
	 * operation.
	 * @param input_descriptors The input operand descriptors involved in the
	 * operation.
	 * @param queue The command queue where the built program is
	 * intended to be used.
	 * @param cache Optional cache for backend-private resources, forwarded
	 * to the selected builder.
	 * @return std::shared_ptr<program> The executable program suited
	 * for the requested operation and operand descriptors.
	 * @throws std::invalid_argument If the signature of the operation does
	 * not accept the operands.
	 * @throws std::out_of_range If the operation names an axis beyond the
	 * rank of the operands.
	 * @throws unsupported_operation_error If no registered builder supports
	 * the operation with these operand descriptors on this queue, that is,
	 * if is_supported() is false.
	 */
	std::shared_ptr<program> build(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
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
