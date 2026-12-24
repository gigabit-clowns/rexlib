// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_1d_map_kernel.hpp"

#include <backends/cpu/em/parameters/ctf_optics/contrast_transfer_function_1d_run.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
ctf_1d_map_kernel<T>::ctf_1d_map_kernel(
	unary_run_function<T> sine,
	const portable::contrast_transfer_function_1d<T> &function
) noexcept
	: m_sine(sine)
	, m_function(function)
{
}

template <typename T>
template <typename Stride>
inline
void ctf_1d_map_kernel<T>::operator()(
	const std::tuple<T*> &pointers,
	const std::tuple<Stride> &strides,
	std::size_t count,
	const multidimensional_index &index
) const noexcept
{
	evaluate_run(
		m_sine,
		m_function,
		static_cast<T>(index[0]),
		count,
		make_strided_pointer_iterator(
			std::get<0>(pointers),
			std::get<0>(strides)
		)
	);
}

} // namespace cpu
} // namespace rexlib
