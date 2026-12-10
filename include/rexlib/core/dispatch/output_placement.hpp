// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/operation/operand_specification.hpp>

#include <rexlib/core/platform/dynamic_shared_object.h>

#include <cstddef>

namespace rexlib
{

/**
 * @brief Interface deciding where and how an output that the signature
 * deduces is to be laid out.
 *
 * The signature decides the shape and data type of an output; a placement
 * adds the memory layout and resource a program is built against. It is
 * asked only for outputs the signature has already admitted.
 */
class REXLIB_API output_placement
{
public:
	output_placement() noexcept;
	output_placement(const output_placement &other) = delete;
	output_placement(output_placement &&other) = delete;
	virtual ~output_placement();

	output_placement&
	operator=(const output_placement &other) = delete;
	output_placement&
	operator=(output_placement &&other) = delete;

	/**
	 * @brief Place a deduced output.
	 *
	 * @param output Index of the output among the operation's outputs.
	 * @param specification The shape and data type the signature deduced.
	 * @return operand_descriptor The output, with the shape and data type
	 * of @p specification.
	 */
	virtual operand_descriptor place(
		std::size_t output,
		const operand_specification &specification
	) const = 0;
};

} // namespace rexlib
