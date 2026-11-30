// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/skeletons/fourier/fourier_layout_plan.hpp>

#include <rexlib/core/platform/attributes.hpp>
#include <rexlib/ops/fourier/fourier_normalization.hpp>

#include <complex>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Transform a half spectrum back into the real signal it came from.
 *
 * @tparam Fft The Fourier transform algorithm, such as @ref pocketfft_fft.
 * It is constructed from the plan, and provides a complex_to_real member with
 * the signature pocketfft_fft has.
 */
template <typename Fft>
class complex_to_real_fourier_transform
{
public:
	/**
	 * @brief The Fourier transform algorithm.
	 */
	using fft_type = Fft;

	/**
	 * @brief Construct the transform an operation asks for over a plan.
	 *
	 * @tparam Op The operation. It names which of the transform pair
	 * carries the scaling through get_normalization().
	 * @param operation The operation.
	 * @param plan The planned transform. The algorithm prepares for it.
	 */
	template <typename Op>
	complex_to_real_fourier_transform(
		const Op &operation,
		const fourier_layout_plan &plan
	);

	/**
	 * @brief Get the domain each operand lives in.
	 *
	 * @return fourier_transform_kind Always
	 * fourier_transform_kind::complex_to_real.
	 */
	static fourier_transform_kind get_kind() noexcept;

	/**
	 * @brief Transform a half spectrum back.
	 *
	 * @tparam T The component type.
	 * @param plan The planned transform.
	 * @param output The real operand, displaced by its offset.
	 * @param input The half spectrum, displaced by its offset.
	 * @param schedule The threads to spread the transform over.
	 */
	template <typename T>
	void operator()(
		const fourier_layout_plan &plan,
		T *output,
		const std::complex<T> *input,
		const loop_schedule &schedule
	) const;

private:
	ops::fourier_normalization m_normalization;
	REXLIB_NO_UNIQUE_ADDRESS fft_type m_fft;
};

} // namespace cpu
} // namespace rexlib

#include "complex_to_real_fourier_transform.inl"
