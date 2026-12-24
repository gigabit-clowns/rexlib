// SPDX-License-Identifier: GPL-3.0-only

#include "contrast_transfer_function_1d_run.hpp"

#include <backends/cpu/em/parameters/ctf_optics/sine_run.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T, typename Output>
inline
void evaluate_run(
	unary_run_function<T> sine,
	const portable::contrast_transfer_function_1d<T> &function,
	T first,
	std::size_t count,
	Output values
) noexcept
{
	evaluate_sine_run<T>(
		sine,
		[function, first](T offset)
		{
			const auto k = first + offset;
			return function.compute_squared_phase(k * k);
		},
		count,
		values
	);
}

} // namespace cpu
} // namespace rexlib
