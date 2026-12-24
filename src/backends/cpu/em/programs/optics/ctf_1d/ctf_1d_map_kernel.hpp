// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/indices/multidimensional_index.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <rexlib/backends/portable/em/parameters/ctf_optics/contrast_transfer_function_1d.hpp> // editorconfig-checker-disable-line

#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Run kernel evaluating the CTF of one signal over its half
 * spectrum.
 *
 * @tparam T The real type of the CTF, float or double.
 *
 * @see em::ctf_1d_operation
 */
template <typename T>
class ctf_1d_map_kernel
{
public:
	/**
	 * @brief Construct the map of one signal.
	 *
	 * @param sine Evaluates the sine.
	 * @param function The CTF of the signal.
	 */
	ctf_1d_map_kernel(
		unary_run_function<T> sine,
		const portable::contrast_transfer_function_1d<T> &function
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
	portable::contrast_transfer_function_1d<T> m_function;
};

} // namespace cpu
} // namespace rexlib

#include "ctf_1d_map_kernel.inl"
