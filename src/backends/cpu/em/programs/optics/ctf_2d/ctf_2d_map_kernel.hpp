// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/indices/multidimensional_index.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <rexlib/backends/portable/em/parameters/ctf_optics/contrast_transfer_function_2d.hpp> // editorconfig-checker-disable-line

#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Run kernel evaluating the CTF of one image over its half spectrum.
 *
 * A run goes along the rows or along the columns of the half spectrum,
 * whichever the innermost axis of the traversal walks.
 *
 * @tparam T The real type of the CTF, float or double.
 *
 * @see em::ctf_2d_operation
 */
template <typename T>
class ctf_2d_map_kernel
{
public:
	/**
	 * @brief Construct the map of one image.
	 *
	 * @param sine Evaluates the sine.
	 * @param function The CTF of the image.
	 * @param extent The number of pixels n along each axis of the image.
	 */
	ctf_2d_map_kernel(
		unary_run_function<T> sine,
		const portable::contrast_transfer_function_2d<T> &function,
		std::size_t extent
	) noexcept;

	/**
	 * @brief Evaluate the CTF at a run of frequencies.
	 *
	 * @param pointers The first result element of the run.
	 * @param strides The stride of the result, in elements.
	 * @param count The number of elements of the run.
	 * @param index The position of the run within the half spectrum.
	 */
	template <typename Stride>
	void operator()(
		const std::tuple<T*> &pointers,
		const std::tuple<Stride> &strides,
		std::size_t count,
		const multidimensional_index &index
	) const noexcept;

private:
	unary_run_function<T> m_sine;
	T compute_row_frequency(std::size_t row) const noexcept;

	portable::contrast_transfer_function_2d<T> m_function;
	std::size_t m_extent;
	std::size_t m_first_negative_row;
};

} // namespace cpu
} // namespace rexlib

#include "ctf_2d_map_kernel.inl"
