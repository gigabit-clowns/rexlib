// SPDX-License-Identifier: GPL-3.0-only

#include "contrast_transfer_function_2d_run.hpp"

#include <backends/cpu/em/parameters/ctf_optics/sine_run.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T, typename Output>
inline
void evaluate_run_along_x(
	unary_run_function<T> sine,
	const portable::contrast_transfer_function_2d<T> &function,
	T k_x,
	T k_y,
	std::size_t count,
	Output values
) noexcept
{
	evaluate_sine_run<T>(
		sine,
		[function, k_x, k_y](T offset)
		{
			return function.compute_phase(k_x + offset, k_y);
		},
		count,
		values
	);
}

template <typename T, typename Output>
inline
void evaluate_run_along_y(
	unary_run_function<T> sine,
	const portable::contrast_transfer_function_2d<T> &function,
	T k_x,
	T k_y,
	std::size_t count,
	Output values
) noexcept
{
	evaluate_sine_run<T>(
		sine,
		[function, k_x, k_y](T offset)
		{
			return function.compute_phase(k_x, k_y + offset);
		},
		count,
		values
	);
}

} // namespace cpu
} // namespace rexlib
