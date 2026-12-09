// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <memory>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Work the host does at a point of a stream.
 *
 * It runs on a thread of the driver, so it calls no CUDA function, and it
 * cannot fail.
 */
class host_work
{
public:
	host_work() noexcept = default;
	host_work(const host_work &other) = delete;
	host_work(host_work &&other) = delete;
	virtual ~host_work();

	host_work& operator=(const host_work &other) = delete;
	host_work& operator=(host_work &&other) = delete;

	/**
	 * @brief Do the work.
	 */
	virtual void run() noexcept = 0;
};

/**
 * @brief Have the host do some work once the stream reaches this point, and
 * the stream wait for it before it goes on.
 *
 * The step owns the work and destroys it once it has run, on the driver's
 * thread, so the work holds nothing whose destruction needs another thread
 * or calls into CUDA. If the stream fails before it gets there the work
 * never runs, and is never destroyed.
 *
 * @param stream The stream.
 * @param work The work. Can not be nullptr.
 *
 * @throws std::invalid_argument If @p work is nullptr.
 * @throws error If the step cannot be enqueued. The work is destroyed then.
 */
void enqueue_host_step(cudaStream_t stream, std::unique_ptr<host_work> work);

/**
 * @brief Tell the thread sanitizer that every host step finished so far
 * happens before what the calling thread does next.
 *
 * A wait for a point of a stream returns after the host steps before that
 * point have finished, but the driver keeps that order where the thread
 * sanitizer does not look, and so it would report what the waiting thread
 * then does to their memory as a race. Each wait of the host for CUDA work
 * calls this once it has returned. It does nothing in a build without the
 * thread sanitizer.
 */
void observe_finished_host_steps() noexcept;

} // namespace cuda
} // namespace rexlib
