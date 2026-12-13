// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../skeletons/fourier/fourier_transform_geometry.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/ops/fourier/fourier_normalization.hpp>

#include <cstddef>
#include <memory>
#include <mutex>
#include <vector>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

class event;

/**
 * @brief A cuFFT plan of transforms on one device, which streams share:
 * complex ones, or real ones to or from a half spectrum.
 *
 * Built without a work area of its own: each transform is handed one, so
 * that transforms on several streams can run at the same time. A transform
 * sets the plan's stream and work area and is issued under one lock, so
 * that two threads never interleave them.
 *
 * Destroying the plan waits for the transforms issued through it, since
 * cuFFT does not say whether destroying a plan in use is safe.
 */
class cufft_plan
{
public:
	/**
	 * @brief Plan a batch of transforms.
	 *
	 * @param geometry The batch, whose kind says the domain of each side.
	 * @param complex_type The complex element type, complex_float32 or
	 * complex_float64; a real side has elements of its parts.
	 * @param ordinal The device the transforms run on.
	 *
	 * @throws std::invalid_argument If @p complex_type is not one of the
	 * two.
	 * @throws std::bad_alloc If the device has no memory for the plan.
	 * @throws error If cuFFT refuses the plan.
	 */
	cufft_plan(
		const fourier_transform_geometry &geometry,
		numerical_type complex_type,
		int ordinal
	);
	cufft_plan(const cufft_plan &other) = delete;
	cufft_plan(cufft_plan &&other) = delete;
	~cufft_plan();

	cufft_plan& operator=(const cufft_plan &other) = delete;
	cufft_plan& operator=(cufft_plan &&other) = delete;

	/**
	 * @brief Get the size of the work area a transform needs.
	 *
	 * @return std::size_t Bytes, possibly zero.
	 */
	std::size_t get_work_size() const noexcept;

	/**
	 * @brief Issue a batch of transforms on a stream.
	 *
	 * Returns once they are issued. The device of the plan is the current
	 * one.
	 *
	 * @param direction Which way round to transform. Unnormalised. A
	 * transform from a real side goes forward, and one to a real side goes
	 * back.
	 * @param output Where the transforms write, aligned to the element.
	 * @param input Where they read: @p output, or memory that does not
	 * overlap it. It is left as it was when it is not @p output, unless the
	 * output is real: a transform from a half spectrum may overwrite its
	 * input, so it is given memory nothing reads afterwards.
	 * @param work_area At least @ref get_work_size bytes, aligned to the
	 * element, which no other transform uses until these are done. May be
	 * null when the size is zero.
	 * @param stream The stream the transforms are issued on.
	 *
	 * @throws error If they could not be issued.
	 */
	void execute(
		ops::fourier_direction direction,
		void *output,
		const void *input,
		void *work_area,
		cudaStream_t stream
	) const;

private:
	int m_handle;
	int m_ordinal;
	fourier_transform_kind m_kind;
	bool m_double_precision;
	std::size_t m_work_size;
	mutable std::mutex m_mutex;
	/// One event after each batch of transforms that may still run.
	mutable std::vector<std::unique_ptr<event>> m_pending;
	/// Events whose transforms are done, kept for reuse.
	mutable std::vector<std::unique_ptr<event>> m_idle;
};

} // namespace cuda
} // namespace rexlib
