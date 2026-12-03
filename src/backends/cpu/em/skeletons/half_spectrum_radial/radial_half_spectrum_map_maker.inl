// SPDX-License-Identifier: GPL-3.0-only

#include "radial_half_spectrum_map_maker.hpp"

namespace rexlib
{
namespace cpu
{

inline
radial_half_spectrum_map_maker::radial_half_spectrum_map_maker(
	std::size_t extent,
	std::ptrdiff_t profile_stride
) noexcept
	: m_extent(extent)
	, m_profile_stride(profile_stride)
{
}

template <typename T>
inline
radial_half_spectrum_map_kernel<T> radial_half_spectrum_map_maker::make_map(
	const std::tuple<const T*> &inputs
) const noexcept
{
	return radial_half_spectrum_map_kernel<T>(
		std::get<0>(inputs),
		m_profile_stride,
		m_extent
	);
}

} // namespace cpu
} // namespace rexlib
