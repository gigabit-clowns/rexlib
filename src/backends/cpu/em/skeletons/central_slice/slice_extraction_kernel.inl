// SPDX-License-Identifier: GPL-3.0-only

#include "slice_extraction_kernel.hpp"

#include <backends/cpu/em/skeletons/central_slice/shell_weights.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
slice_extraction_kernel<T>::slice_extraction_kernel(
	const em::gridding_window &window,
	const operand_core &slice_core,
	const operand_core &volume_core,
	const operand_core &transform_core,
	std::ptrdiff_t radial_stride
)
	: m_extractor(window, slice_core, volume_core, transform_core)
	, m_extent(slice_core.get_extent(0))
	, m_shell_count(slice_core.get_extent(1))
	, m_radial_stride(radial_stride)
{
}

template <typename T>
inline
void slice_extraction_kernel<T>::operator()(
	const loop_schedule &inner,
	complex_type *slice,
	const prepared_slice_volume<T> &volume,
	const T *transform,
	const T *radial_weights
) const
{
	const slice_disc disc(
		m_extent,
		find_last_shell(radial_weights, m_radial_stride, m_shell_count)
	);
	m_extractor.extract(
		inner,
		slice,
		volume,
		transform,
		radial_weights,
		m_radial_stride,
		disc
	);
}

template <typename T>
inline
std::size_t slice_extraction_kernel<T>::get_guard() const noexcept
{
	return m_extractor.get_guard();
}

template <typename T>
inline
std::size_t slice_extraction_kernel<T>::get_element_cost() const noexcept
{
	return m_extractor.get_slice_cost();
}

template <typename T>
inline
std::size_t slice_extraction_kernel<T>::get_inner_count() const noexcept
{
	return m_extractor.get_row_count();
}

} // namespace cpu
} // namespace rexlib
