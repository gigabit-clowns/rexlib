// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/hardware/command_queue.hpp>

#include <memory>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

class device_profile;
class event_recorder;
class stream_timeline;

/**
 * @brief CUDA implementation of @ref rexlib::command_queue, backed by a
 * cudaStream_t.
 *
 * The queue owns the stream. Its @ref stream_timeline is shared with the
 * tokens of its commands, and outlives it.
 *
 * A command runs @ref stream_program objects only. Its buffers can be of any
 * kind: a buffer this backend did not allocate has nobody to keep its memory
 * until the work ends, so a command that holds one is finished before
 * @ref submit returns.
 *
 * A command is waited for, launched and tracked with the queue's device
 * current, whichever was current before; that one is current again when
 * @ref submit returns.
 *
 * Thread safe. Commands submitted at the same time may each end up waiting
 * for what the other depends on.
 */
class cuda_command_queue final
	: public command_queue
{
public:
	using handle = cudaStream_t;

	/**
	 * @brief Create a queue on a device.
	 *
	 * @param ordinal Ordinal of the device.
	 * @param recorder Captures the points of the stream that say when a
	 * command has finished. Must serve the same device. Can not be nullptr.
	 * @param profile The profile of the device, handed to the programs it
	 * launches. Can not be nullptr.
	 *
	 * @throws std::invalid_argument If @p recorder or @p profile is nullptr.
	 * @throws error If the stream could not be created.
	 */
	cuda_command_queue(
		int ordinal,
		std::shared_ptr<event_recorder> recorder,
		std::shared_ptr<const device_profile> profile
	);
	cuda_command_queue(const cuda_command_queue &other) = delete;
	cuda_command_queue(cuda_command_queue &&other) = delete;
	~cuda_command_queue() override;

	cuda_command_queue& operator=(const cuda_command_queue &other) = delete;
	cuda_command_queue& operator=(cuda_command_queue &&other) = delete;

	handle get_handle() const noexcept;
	int get_ordinal() const noexcept;

	/**
	 * @brief Get the profile of the device of this queue.
	 *
	 * @return const device_profile& The profile.
	 */
	const device_profile& get_profile() const noexcept;

	/**
	 * @brief Get the timeline of the commands of this queue.
	 *
	 * @return const std::shared_ptr<stream_timeline>& The timeline. Never
	 * null.
	 */
	const std::shared_ptr<stream_timeline>& get_timeline() const noexcept;

	/**
	 * @brief Block the calling thread until the stream is idle.
	 *
	 * @throws error If the stream cannot be synchronized.
	 */
	void synchronize() const;

	command_token submit(command cmd) override;

	/**
	 * @brief Downcast a queue to this backend's implementation.
	 *
	 * @param queue The queue to be cast.
	 * @return cuda_command_queue& The same queue, as a CUDA queue.
	 *
	 * @throws std::invalid_argument If the queue was not created by this
	 * backend.
	 */
	static cuda_command_queue& cast(command_queue &queue);

	/**
	 * @brief Downcast a queue to this backend's implementation.
	 *
	 * @param queue The queue to be cast.
	 * @return const cuda_command_queue& The same queue, as a CUDA queue.
	 *
	 * @throws std::invalid_argument If the queue was not created by this
	 * backend.
	 */
	static const cuda_command_queue& cast(const command_queue &queue);

	/**
	 * @brief Downcast a queue to this backend's implementation, if it is one.
	 *
	 * @param queue The queue to be cast.
	 * @return cuda_command_queue* The same queue, as a CUDA queue, or nullptr
	 * if this backend did not create it.
	 */
	static cuda_command_queue* try_cast(command_queue &queue) noexcept;

	/**
	 * @brief Downcast a queue to this backend's implementation, if it is one.
	 *
	 * @param queue The queue to be cast.
	 * @return const cuda_command_queue* The same queue, as a CUDA queue, or
	 * nullptr if this backend did not create it.
	 */
	static const cuda_command_queue* try_cast(
		const command_queue &queue
	) noexcept;

private:
	std::shared_ptr<stream_timeline> m_timeline;
	std::shared_ptr<const device_profile> m_profile;
	handle m_stream;
	int m_ordinal;

	void wait_for(const command_token &dependency) const;
	command_token track(const command &cmd) const;
};

} // namespace cuda
} // namespace rexlib
