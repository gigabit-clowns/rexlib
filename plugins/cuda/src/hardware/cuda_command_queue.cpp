// SPDX-License-Identifier: GPL-3.0-only

#include "cuda_command_queue.hpp"

#include "caching_allocator/cuda_buffer.hpp"
#include "device_guard.hpp"
#include "device_profile.hpp"
#include "error.hpp"
#include "event_recorder.hpp"
#include "host_step.hpp"
#include "launch_context.hpp"
#include "stream_program.hpp"
#include "stream_timeline.hpp"

#include <rexlib/core/hardware/command.hpp>
#include <rexlib/core/hardware/command_token.hpp>
#include <rexlib/core/span.hpp>

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Check whether every buffer was allocated by this backend. Written for
/// both the buffers a command writes and the ones it only reads.
template <typename Buffer>
bool are_own_buffers(span<const std::shared_ptr<Buffer>> operands) noexcept
{
	return std::all_of(
		operands.begin(),
		operands.end(),
		[] (const auto &operand) noexcept
		{
			return dynamic_cast<const cuda_buffer*>(operand.get()) != nullptr;
		}
	);
}

/// Tell buffers of this backend that a command uses them.
template <typename Buffer>
void record_use(
	span<const std::shared_ptr<Buffer>> operands,
	const command_token &token
)
{
	for (const auto &operand : operands)
	{
		static_cast<const cuda_buffer&>(*operand).record_use(token);
	}
}

} // anonymous namespace

cuda_command_queue::cuda_command_queue(
	int ordinal,
	std::shared_ptr<event_recorder> recorder,
	std::shared_ptr<const device_profile> profile
)
	: m_timeline(std::make_shared<stream_timeline>(std::move(recorder)))
	, m_profile(std::move(profile))
	, m_stream(nullptr)
	, m_ordinal(ordinal)
{
	if (!m_profile)
	{
		throw std::invalid_argument(
			"cuda_command_queue: Expected the profile of its device."
		);
	}

	// Non-blocking, so that queues are only ever ordered against each other
	// through events and never implicitly through the legacy default stream.
	const device_guard guard(ordinal);
	REXLIB_CUDA_CHECK(
		cudaStreamCreateWithFlags(&m_stream, cudaStreamNonBlocking)
	);
}

cuda_command_queue::~cuda_command_queue()
{
	// Acts on the device that owns the stream, so the current one is
	// irrelevant here.
	REXLIB_CUDA_CHECK_NO_THROW( cudaStreamDestroy(m_stream) );
}

cuda_command_queue::handle cuda_command_queue::get_handle() const noexcept
{
	return m_stream;
}

int cuda_command_queue::get_ordinal() const noexcept
{
	return m_ordinal;
}

const std::shared_ptr<stream_timeline>&
cuda_command_queue::get_timeline() const noexcept
{
	return m_timeline;
}

void cuda_command_queue::synchronize() const
{
	REXLIB_CUDA_CHECK( cudaStreamSynchronize(m_stream) );
	observe_finished_host_steps();
}

command_token cuda_command_queue::submit(command cmd)
{
	const auto &program = cmd.get_program();
	if (!program)
	{
		throw std::invalid_argument(
			"cuda_command_queue::submit: Provided command does not have an "
			"associated program."
		);
	}

	const auto *launchable = dynamic_cast<const stream_program*>(program.get());
	if (!launchable)
	{
		throw std::invalid_argument(
			"cuda_command_queue::submit: The program of the command was not "
			"created by the CUDA backend."
		);
	}

	// The device of the stream is the current one while the command is
	// waited for, launched and tracked.
	const device_guard guard(m_ordinal);

	for (const auto &dependency : cmd.get_dependencies())
	{
		wait_for(dependency);
	}

	try
	{
		launchable->launch(
			cmd.get_outputs(),
			cmd.get_inputs(),
			cmd.get_scratch(),
			launch_context(m_stream, m_profile, cmd.get_input_stamps())
		);

		return track(cmd);
	}
	catch (...)
	{
		// Work may have been issued that nothing keeps track of, so it is
		// finished before anyone can drop the memory it runs on.
		REXLIB_CUDA_CHECK_NO_THROW( cudaStreamSynchronize(m_stream) );
		observe_finished_host_steps();
		throw;
	}
}

cuda_command_queue& cuda_command_queue::cast(command_queue &queue)
{
	auto *result = try_cast(queue);
	if (!result)
	{
		throw std::invalid_argument(
			"The provided command queue was not created by the CUDA backend."
		);
	}

	return *result;
}

const cuda_command_queue& cuda_command_queue::cast(const command_queue &queue)
{
	const auto *result = try_cast(queue);
	if (!result)
	{
		throw std::invalid_argument(
			"The provided command queue was not created by the CUDA backend."
		);
	}

	return *result;
}

const device_profile& cuda_command_queue::get_profile() const noexcept
{
	return *m_profile;
}

cuda_command_queue* cuda_command_queue::try_cast(command_queue &queue) noexcept
{
	return dynamic_cast<cuda_command_queue*>(&queue);
}

const cuda_command_queue* cuda_command_queue::try_cast(
	const command_queue &queue
) noexcept
{
	return dynamic_cast<const cuda_command_queue*>(&queue);
}

void cuda_command_queue::wait_for(const command_token &dependency) const
{
	const auto &timeline = dependency.get_timeline();

	// The stream runs in order, so a command of this queue is waited for by
	// issuing the work after it.
	if (!timeline || timeline == m_timeline)
	{
		return;
	}

	const auto *other = dynamic_cast<const stream_timeline*>(timeline.get());
	if (other)
	{
		other->enqueue_wait(m_stream, dependency.get_id());
	}
	else
	{
		dependency.wait();
	}
}

command_token cuda_command_queue::track(const command &cmd) const
{
	// Nobody would keep the memory of a buffer of another kind until the
	// work ends, so the work ends here.
	if (
		!are_own_buffers(cmd.get_outputs()) ||
		!are_own_buffers(cmd.get_inputs()) ||
		!are_own_buffers(cmd.get_scratch())
	)
	{
		synchronize();
		return command_token();
	}

	const command_token result(m_timeline, m_timeline->record(m_stream));
	record_use(cmd.get_outputs(), result);
	record_use(cmd.get_inputs(), result);
	record_use(cmd.get_scratch(), result);

	return result;
}

} // namespace cuda
} // namespace rexlib
