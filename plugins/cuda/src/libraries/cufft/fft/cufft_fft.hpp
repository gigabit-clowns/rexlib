// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../skeletons/fourier/fourier_transform_geometry.hpp"

#include <rexlib/core/numerical/fixed_width_float.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/ops/fourier/fourier_normalization.hpp>

#include <complex>
#include <cstddef>
#include <memory>
#include <type_traits>

#include <cuda_runtime_api.h>

namespace rexlib
{

class program_cache;

namespace cuda
{

class cufft_plan;

/**
 * @brief The Fourier transform algorithm of cuFFT, for the fourier
 * skeleton.
 *
 * Prepares a batch of transforms on one device, complex ones or real ones to
 * or from a half spectrum, and issues it on a stream. The plan is kept in
 * the program cache when there is one, so the programs of transforms of one
 * geometry share it, with every stream of the device; the work area is the
 * caller's. cuFFT computes in single and double precision; see
 * @ref supports.
 */
class cufft_fft final
{
public:
	/**
	 * @brief Whether cuFFT transforms elements of the types of the pivots.
	 *
	 * Half precision is left out, as on the CPU: cuFFT takes it only for
	 * extents that are powers of two.
	 *
	 * @tparam Pivots The element type of each pivot of the type rule.
	 */
	template <typename... Pivots>
	struct supports;

	/**
	 * @brief Prepare a batch of transforms.
	 *
	 * @param geometry The batch.
	 * @param complex_type The complex element type, complex_float32 or
	 * complex_float64; a real side has elements of its parts.
	 * @param ordinal The device the transforms run on.
	 * @param cache Where the plan is looked up and kept. May be null.
	 *
	 * @throws std::bad_alloc If the device has no memory for the plan.
	 * @throws error If cuFFT refuses the plan.
	 */
	cufft_fft(
		const fourier_transform_geometry &geometry,
		numerical_type complex_type,
		int ordinal,
		program_cache *cache
	);

	/**
	 * @brief Get the size of the work area a batch needs.
	 *
	 * @return std::size_t Bytes, possibly zero.
	 */
	std::size_t get_work_size() const noexcept;

	/**
	 * @brief Issue the batch of transforms on a stream.
	 *
	 * @param direction Which way round to transform. Unnormalised. A
	 * transform from a real input goes forward, and one to a real output
	 * goes back.
	 * @param output Where the transforms write.
	 * @param input Where they read: @p output, or memory that does not
	 * overlap it, which is left as it was unless the output is real. A
	 * transform from a half spectrum may overwrite its input.
	 * @param work_area At least @ref get_work_size bytes, aligned to the
	 * element, which nothing else uses until the transforms are done.
	 * @param stream The stream, of the device of the batch, which is the
	 * current one.
	 *
	 * @throws error If the transforms could not be issued.
	 */
	void transform(
		ops::fourier_direction direction,
		void *output,
		const void *input,
		void *work_area,
		cudaStream_t stream
	) const;

private:
	std::shared_ptr<const cufft_plan> m_plan;
};

template <typename Pivot>
struct cufft_fft::supports<Pivot>
	: std::integral_constant<
		bool,
		std::is_same<Pivot, float32_t>::value ||
			std::is_same<Pivot, float64_t>::value ||
			std::is_same<Pivot, std::complex<float32_t>>::value ||
			std::is_same<Pivot, std::complex<float64_t>>::value
	>
{
};

} // namespace cuda
} // namespace rexlib
