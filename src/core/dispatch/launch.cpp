// SPDX-License-Identifier: GPL-3.0-only

#include "launch.hpp"

#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/command.hpp>
#include <rexlib/core/hardware/command_queue.hpp>
#include <rexlib/core/hardware/content_stamp.hpp>
#include <rexlib/core/hardware/device_context.hpp>
#include <rexlib/core/hardware/memory_allocator.hpp>
#include <rexlib/core/hardware/program.hpp>
#include <rexlib/core/hardware/program_scratch_requirement.hpp>
#include <rexlib/core/ndarray/access_hazard_tracker.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>

#include <core/config.hpp>
#include <core/logger.hpp>
#include <core/ndarray/array_implementation.hpp>

#include <sstream>
#include <stdexcept>
#include <vector>

#include <boost/container/small_vector.hpp>

namespace rexlib
{

namespace
{

[[noreturn]] void throw_no_storage(const char *kind, std::size_t index)
{
	std::ostringstream oss;
	oss << "launch: " << kind << " operand at index " << index
		<< " does not have associated storage.";
	throw std::invalid_argument(oss.str());
}

std::vector<std::shared_ptr<buffer>> share_output_storage(
	span<const array> operands
)
{
	std::vector<std::shared_ptr<buffer>> result(operands.size());

	for (std::size_t i = 0; i < operands.size(); ++i)
	{
		// Taken from the implementation: the stamp of what the command
		// writes is renewed here, where array::share_storage() would revoke
		// it.
		const auto *implementation = operands[i].get_implementation();
		if (implementation)
		{
			result[i] = implementation->share_storage();
		}

		if (!result[i])
		{
			throw_no_storage("Output", i);
		}
	}

	return result;
}

std::vector<std::shared_ptr<const buffer>> share_input_storage(
	span<const const_array_ref> operands
)
{
	std::vector<std::shared_ptr<const buffer>> result(operands.size());

	for (std::size_t i = 0; i < operands.size(); ++i)
	{
		result[i] = operands[i].share_storage();
		if (!result[i])
		{
			throw_no_storage("Input", i);
		}
	}

	return result;
}

boost::container::small_vector<
	content_stamp,
	REXLIB_SMALL_INPUT_OPERAND_COUNT
>
read_content_stamps(span<const const_array_ref> operands)
{
	boost::container::small_vector<
		content_stamp,
		REXLIB_SMALL_INPUT_OPERAND_COUNT
	> result(operands.size());

	for (std::size_t i = 0; i < operands.size(); ++i)
	{
		const auto *implementation = operands[i].get_implementation();
		REXLIB_ASSERT(implementation);
		result[i] = implementation->get_content_stamp_source()->get();
	}

	return result;
}

std::vector<command_token> collect_dependencies(
	span<const array> output_operands,
	span<const const_array_ref> input_operands
)
{
	std::vector<command_token> result;

	for (const auto &input_operand : input_operands)
	{
		const auto *tracker = input_operand.get_access_hazard_tracker();
		REXLIB_ASSERT(tracker);
		tracker->collect(read_only, result);
	}

	for (const auto &output_operand : output_operands)
	{
		const auto *tracker = output_operand.get_access_hazard_tracker();
		REXLIB_ASSERT(tracker);
		tracker->collect(read_write, result);
	}

	return result;
}

std::vector<std::shared_ptr<buffer>> allocate_scratch(
	span<const program_scratch_requirement> requirements,
	const device_context &device,
	command_queue &queue,
	std::vector<command_token> &dependencies
)
{
	std::vector<std::shared_ptr<buffer>> result(requirements.size());

	for (std::size_t i = 0; i < requirements.size(); ++i)
	{
		const auto &requirement = requirements[i];
		const auto size = requirement.get_size();
		const auto alignment = requirement.get_alignment();
		const auto affinity = requirement.get_affinity();
		const auto &allocator = device.get_allocator(affinity);

		command_token pending;
		result[i] = allocator->allocate(size, alignment, &queue, pending);
		if (!pending.is_empty())
		{
			dependencies.push_back(std::move(pending));
		}
	}

	return result;
}

void track_accesses(
	const command_token &token,
	span<const array> output_operands,
	span<const const_array_ref> input_operands
)
{
	for (const auto &input_operand : input_operands)
	{
		input_operand.get_access_hazard_tracker()->add(token, read_only);
	}

	// Recorded last: an operand that is also an input ends up written.
	for (const auto &output_operand : output_operands)
	{
		output_operand.get_access_hazard_tracker()->add(token, write_only);
	}
}

/**
 * @brief Tells that a command writes arrays, for as long as it is submitted.
 *
 * What is known of their contents ends when the submission starts, so that a
 * command that fails midway has written them all the same. It ends again
 * when the submission is over, whether the command is in the trackers by
 * then or the submission failed: a stamp read in between, from another
 * thread, may stand for contents taken without waiting for the command.
 */
class write_notice final
{
public:
	explicit write_notice(span<const array> operands) noexcept
		: m_operands(operands)
	{
		renew();
	}

	write_notice(const write_notice &other) = delete;
	write_notice(write_notice &&other) = delete;

	~write_notice()
	{
		renew();
	}

	write_notice& operator=(const write_notice &other) = delete;
	write_notice& operator=(write_notice &&other) = delete;

private:
	span<const array> m_operands;

	void renew() const noexcept
	{
		for (const auto &operand : m_operands)
		{
			operand.get_implementation()->get_content_stamp_source()->renew();
		}
	}

};

} // anonymous namespace

void launch(
	std::shared_ptr<const program> program,
	span<const array> output_operands,
	span<const const_array_ref> input_operands,
	const device_context &device
)
{
	if (!program)
	{
		throw std::invalid_argument("launch: Expected a program.");
	}

	const auto &queue = device.get_active_queue();
	if (!queue)
	{
		throw std::invalid_argument(
			"launch: Expected a device context with a dereferenceable active "
			"queue."
		);
	}

	auto output_storages = share_output_storage(output_operands);
	auto input_storages = share_input_storage(input_operands);

	// Read before the dependencies are collected, and before the outputs
	// are told to be written. A stamp read later could be that of a write
	// this command does not wait for, and an input that is also an output
	// is read as it stands before this command.
	const auto input_stamps = read_content_stamps(input_operands);

	auto dependencies = collect_dependencies(output_operands, input_operands);
	auto scratch = allocate_scratch(
		program->get_scratch_requirements(),
		device,
		*queue,
		dependencies
	);

	command cmd(std::move(program));
	cmd.bind_outputs(std::move(output_storages))
		.bind_inputs(std::move(input_storages))
		.bind_input_stamps(
			make_span(input_stamps.data(), input_stamps.size())
		)
		.bind_scratch(std::move(scratch))
		.bind_dependencies(std::move(dependencies));

	const write_notice notice(output_operands);
	const auto token = queue->submit(std::move(cmd));
	track_accesses(token, output_operands, input_operands);
}

} // namespace rexlib
