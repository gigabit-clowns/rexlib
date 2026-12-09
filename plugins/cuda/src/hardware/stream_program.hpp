// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/hardware/program.hpp>
#include <rexlib/core/span.hpp>

#include <memory>

namespace rexlib
{

class buffer;

namespace cuda
{

class launch_context;

/**
 * @brief A program of the CUDA backend: work that is issued on a stream.
 */
class stream_program
	: public rexlib::program
{
public:
	stream_program() noexcept;
	stream_program(const stream_program &other) = delete;
	stream_program(stream_program &&other) = delete;
	~stream_program() override;

	stream_program& operator=(const stream_program &other) = delete;
	stream_program& operator=(stream_program &&other) = delete;

	/**
	 * @brief Issue the work of this program on a stream.
	 *
	 * Returns once the work is issued. It may still be running by then, and
	 * runs after whatever the stream was given before. The device of the
	 * stream is the current one.
	 *
	 * @param output_operands The buffers the program writes.
	 * @param input_operands The buffers the program reads.
	 * @param scratch_operands One buffer for each requirement of
	 * @ref get_scratch_requirements, in that order.
	 * @param context The stream the work is issued on, and the profile of its
	 * device.
	 *
	 * @throws std::exception If the work could not be issued.
	 */
	virtual void launch(
		span<const std::shared_ptr<buffer>> output_operands,
		span<const std::shared_ptr<const buffer>> input_operands,
		span<const std::shared_ptr<buffer>> scratch_operands,
		const launch_context &context
	) const = 0;
};

} // namespace cuda
} // namespace rexlib
