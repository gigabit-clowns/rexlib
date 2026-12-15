// SPDX-License-Identifier: GPL-3.0-only

#include "axis_phase.hpp"

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_translation.hpp> // editorconfig-checker-disable-line

#include <cstdint>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
void fill_axis_phase(
	std::complex<T> *out,
	std::size_t count,
	std::size_t extent,
	double shift
) noexcept
{
	// The translation by -shift, whose factor of k is exp(2 pi i k shift /
	// extent), reduces the phase before it rounds; computed in double
	// precision whatever T is.
	const portable::half_spectrum_translation<std::complex<double>>
		translation(extent, -shift, 0.0);
	const auto half = extent / 2;
	for (std::size_t j = 0; j < count; ++j)
	{
		const auto frequency = j <= half
			? static_cast<std::int32_t>(j)
			: static_cast<std::int32_t>(j) - static_cast<std::int32_t>(extent);
		const auto factor = translation(frequency, 0);
		out[j] = std::complex<T>(
			static_cast<T>(factor.real()),
			static_cast<T>(factor.imag())
		);
	}
}

} // namespace cpu
} // namespace rexlib
