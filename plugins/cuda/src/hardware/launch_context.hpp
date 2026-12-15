// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/hardware/content_stamp.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <memory>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

class device_profile;

/**
 * @brief Where a program issues its work: a stream and the profile of the
 * device the stream belongs to, with what is known of the contents of its
 * inputs.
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
	 * @param input_stamps The stamp of the contents of each input buffer,
	 * as the command gives them (command::get_input_stamps), which outlive
	 * the launch. None means that nothing is known of any input.
	 *
	 * @throws std::invalid_argument If @p profile is nullptr.
	 */
	launch_context(
		cudaStream_t stream,
		std::shared_ptr<const device_profile> profile,
		span<const content_stamp> input_stamps = {}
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

	/**
	 * @brief Get the stamp of the contents of an input buffer.
	 *
	 * A program that keeps what it makes of an input sets it on a copy of
	 * the input's descriptor and asks operand_descriptor::has_contents_of
	 * whether what it kept still stands.
	 *
	 * @param input The index of the input buffer.
	 * @return content_stamp Its stamp, or the stamp of no known contents
	 * when the launch was given none for it.
	 */
	content_stamp get_input_stamp(std::size_t input) const noexcept;

private:
	cudaStream_t m_stream;
	std::shared_ptr<const device_profile> m_profile;
	span<const content_stamp> m_input_stamps;
};

} // namespace cuda
} // namespace rexlib
