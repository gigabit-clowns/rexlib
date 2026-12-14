// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <memory>
#include <vector>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

class event;

/**
 * @brief The work that streams issued on a resource of one device and that
 * may still run: an event recorded after each use, so that the resource is
 * destroyed only once they are done.
 *
 * The events of uses that are done are recorded again rather than created
 * anew. It takes no lock: its owner serializes every call, usually with
 * the lock it holds across the use itself.
 */
class stream_use_events
{
public:
	/**
	 * @brief Construct the events of a resource of a device, with none yet.
	 *
	 * @param ordinal Ordinal of the device the uses run on.
	 */
	explicit stream_use_events(int ordinal) noexcept;
	stream_use_events(const stream_use_events &other) = delete;
	stream_use_events(stream_use_events &&other) = delete;
	~stream_use_events();

	stream_use_events& operator=(const stream_use_events &other) = delete;
	stream_use_events& operator=(stream_use_events &&other) = delete;

	/**
	 * @brief Take back the events of uses that are done, and hand out an
	 * event for a use about to be issued.
	 *
	 * Called before the use is issued, so that what may fail is done before
	 * it. The event is handed back to @ref record, after the use.
	 *
	 * @return An event that is not recorded.
	 * @throws error If an event could not be queried or created.
	 */
	std::unique_ptr<event> reserve();

	/**
	 * @brief Record that the work issued so far on a stream uses the
	 * resource.
	 *
	 * @param stream A stream of the device, with the device current.
	 * @param use An event that @ref reserve handed out.
	 * @throws error If the event could not be recorded.
	 */
	void record(cudaStream_t stream, std::unique_ptr<event> use);

	/**
	 * @brief Block until every recorded use is done.
	 *
	 * @throws error If an event could not be waited for.
	 */
	void wait() const;

	/**
	 * @brief Make the work issued next on a stream wait for every recorded
	 * use, without blocking the host.
	 *
	 * @param stream The stream.
	 *
	 * @throws error If the stream could not be made to wait.
	 */
	void wait_on(cudaStream_t stream) const;

private:
	int m_ordinal;
	/// One event after each use that may still run.
	std::vector<std::unique_ptr<event>> m_pending;
	/// Events whose uses are done, kept for reuse.
	std::vector<std::unique_ptr<event>> m_idle;
};

} // namespace cuda
} // namespace rexlib
