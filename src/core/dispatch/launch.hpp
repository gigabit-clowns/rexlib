// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/span.hpp>

#include <memory>

namespace rexlib
{

class array;
class const_array_ref;
class device_context;
class program;

/**
 * @brief Launch a program on arrays.
 *
 * Submits @p program to the active queue of @p device with the storage of
 * the operands, and with scratch taken from the allocators of @p device.
 * The program may be launched any number of times, on these operands or on
 * others that fit the descriptors it was built from.
 *
 * The command runs after the commands that still access its operands, and
 * is recorded on them (see @ref access_hazard_tracker).
 *
 * The command is given what is known of the contents of each input when
 * the call is made (see @ref command::bind_input_stamps). What is known of
 * the contents of each output ends with the call, also when it throws once
 * the command was handed to the queue.
 *
 * @param program The program to launch.
 * @param output_operands The arrays the program writes. They own storage
 * that fits the output descriptors the program was built from.
 * @param input_operands The arrays the program reads. They own storage that
 * fits the input descriptors the program was built from.
 * @param device The allocators and the active queue the program runs with.
 *
 * @throws std::invalid_argument If @p program is null, @p device has no
 * active queue or an operand has no storage.
 */
void launch(
	std::shared_ptr<const program> program,
	span<const array> output_operands,
	span<const const_array_ref> input_operands,
	const device_context &device
);

} // namespace rexlib
