// SPDX-License-Identifier: GPL-3.0-only

#include "axis_phase.hpp"

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_translation.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/platform/constexpr.hpp>

#include <boost/math/constants/constants.hpp>

#include <algorithm>
#include <array>
#include <cstdint>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
void fill_axis_phase(
	sincos_run_function<double> sincos,
	std::complex<T> *out,
	std::size_t count,
	std::size_t extent,
	double shift
) noexcept
{
	// A guess. It is not tuned to any machine.
	REXLIB_CONST_CONSTEXPR std::size_t block_size = 64;

	// The translation by -shift, whose phase at k is that of
	// exp(2 pi i k shift / extent), reduced before it rounds.
	const portable::half_spectrum_translation<std::complex<double>>
		translation(extent, -shift, 0.0);
	const auto half = extent / 2;

	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init)
	std::array<double, block_size> angles;
	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init)
	std::array<double, block_size> sines;
	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init)
	std::array<double, block_size> cosines;
	for (std::size_t begin = 0; begin < count; begin += block_size)
	{
		const auto size = std::min<std::size_t>(count - begin, block_size);
		for (std::size_t i = 0; i < size; ++i)
		{
			const auto j = begin + i;
			const auto frequency = j <= half
				? static_cast<std::int32_t>(j)
				: static_cast<std::int32_t>(j) -
					static_cast<std::int32_t>(extent);
			angles[i] = boost::math::double_constants::two_pi *
				translation.compute_turns(frequency, 0);
		}

		sincos(sines.data(), cosines.data(), angles.data(), size);
		for (std::size_t i = 0; i < size; ++i)
		{
			out[begin + i] = std::complex<T>(
				static_cast<T>(cosines[i]),
				static_cast<T>(sines[i])
			);
		}
	}
}

} // namespace cpu
} // namespace rexlib
