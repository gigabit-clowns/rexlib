// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <core/layout/operand_core.hpp>

#include <rexlib/backends/portable/em/parameters/ctf_optics/ctf_phase_coefficients.hpp> // editorconfig-checker-disable-line

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Evaluates the CTF image of an element of the CTF parameters.
 *
 * An image has n contiguous rows of n / 2 + 1 values: the CTF c(k) at the
 * frequency of each sample of the half spectrum of a slice of extent n.
 * Only the samples of a disc are evaluated.
 *
 * @tparam T The real type of the images, float or double.
 *
 * @see em::match_ctf_slices_likelihood_operation
 */
template <typename T>
class ctf_transfer_evaluator
{
public:
	/**
	 * @brief Construct an evaluator.
	 *
	 * @param coefficients The coefficients of the phase of the CTF.
	 * @param ctf_core The core of the CTF parameters, of extent 4.
	 * @param disc The samples to evaluate.
	 */
	ctf_transfer_evaluator(
		const portable::ctf_phase_coefficients &coefficients,
		const operand_core &ctf_core,
		const slice_disc &disc
	);

	/**
	 * @brief Get the number of values of an image.
	 *
	 * @return std::size_t n (n / 2 + 1).
	 */
	std::size_t get_image_size() const noexcept;

	/**
	 * @brief Evaluate the image of an element.
	 *
	 * @param ctf The four CTF parameters of the element.
	 * @param image Receives the values of the samples of the disc. The
	 * others are left as they are.
	 */
	void evaluate(const T *ctf, T *image) const noexcept;

private:
	unary_run_function<T> m_sine;
	portable::ctf_phase_coefficients m_coefficients;
	std::ptrdiff_t m_stride;
	slice_disc m_disc;
};

} // namespace cpu
} // namespace rexlib

#include "ctf_transfer_evaluator.inl"
