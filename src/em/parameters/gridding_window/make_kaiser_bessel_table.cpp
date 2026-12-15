// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/parameters/gridding_window/make_kaiser_bessel_table.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/platform/assert.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

#include <boost/math/special_functions/bessel.hpp>

namespace rexlib
{
namespace em
{

kaiser_bessel_table make_kaiser_bessel_table(double half_width, double shape)
{
	REXLIB_ASSERT(half_width > 0.0);
	REXLIB_ASSERT(shape >= 0.0);
	REXLIB_ASSERT(shape <= std::log(std::numeric_limits<double>::max()));

	const auto i0 = [](double x)
	{
		return boost::math::cyl_bessel_i(0, x);
	};

	const auto normalization = 1.0 / i0(shape);
	const auto count = static_cast<std::size_t>(
		std::ceil(
			half_width * static_cast<double>(kaiser_bessel_samples_per_voxel)
		)
	);

	// The entry i holds the window at i / count of the half-width, so the
	// entry count holds its value at the half-width itself; two zeros
	// follow, read for any distance from the half-width on.
	std::vector<double> values(count + 3, 0.0);
	for (std::size_t i = 0; i <= count; ++i)
	{
		const auto ratio = static_cast<double>(i) / static_cast<double>(count);
		values[i] = i0(shape * std::sqrt(1.0 - ratio * ratio)) * normalization;
	}

	return kaiser_bessel_table(
		std::move(values),
		static_cast<std::int32_t>(count),
		half_width
	);
}

} // namespace em
} // namespace rexlib
