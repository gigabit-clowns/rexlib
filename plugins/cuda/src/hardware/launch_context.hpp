// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <memory>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

class device_profile;

/**
 * @brief Where a program issues its work: a stream, and the profile of the
 * device the stream belongs to.
 *
 * Built for one launch, during which that device is the current one.
 */
class launch_context
{
public:
	/**
	 * @brief Describe where a launch issues its work.
	 *
	 * @param stream The stream the work is issued on.
	 * @param profile The profile of the device of @p stream. Can not be
	 * nullptr.
	 *
	 * @throws std::invalid_argument If @p profile is nullptr.
	 */
	launch_context(
		cudaStream_t stream,
		std::shared_ptr<const device_profile> profile
	);

	/**
	 * @brief Get the stream the work is issued on.
	 *
	 * @return cudaStream_t The stream.
	 */
	cudaStream_t get_stream() const noexcept;

	/**
	 * @brief Get the profile of the device the work runs on.
	 *
	 * @return const device_profile& The profile.
	 */
	const device_profile& get_profile() const noexcept;

private:
	cudaStream_t m_stream;
	std::shared_ptr<const device_profile> m_profile;
};

} // namespace cuda
} // namespace rexlib
