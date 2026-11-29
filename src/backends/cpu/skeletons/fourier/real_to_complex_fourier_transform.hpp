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
 * @brief Transform a real operand into the half spectrum a real signal needs.
 *
 * @tparam Fft The Fourier transform algorithm, such as @ref pocketfft_fft.
 * It is constructed from the plan, and provides a real_to_complex member with
 * the signature pocketfft_fft has.
 */
template <typename Fft>
class real_to_complex_fourier_transform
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
	real_to_complex_fourier_transform(
		const Op &operation,
		const fourier_layout_plan &plan
	);

	/**
	 * @brief Get the domain each operand lives in.
	 *
	 * @return fourier_transform_kind Always
	 * fourier_transform_kind::real_to_complex.
	 */
	static fourier_transform_kind get_kind() noexcept;

	/**
	 * @brief Transform a real operand forward.
	 *
	 * @tparam T The component type.
	 * @param plan The planned transform.
	 * @param output The half spectrum, displaced by its offset.
	 * @param input The operand to transform, displaced by its offset.
	 * @param schedule The threads to spread the transform over.
	 */
	template <typename T>
	void operator()(
		const fourier_layout_plan &plan,
		std::complex<T> *output,
		const T *input,
		const loop_schedule &schedule
	) const;

private:
	ops::fourier_normalization m_normalization;
	REXLIB_NO_UNIQUE_ADDRESS fft_type m_fft;
};

} // namespace cpu
} // namespace rexlib

#include "real_to_complex_fourier_transform.inl"
