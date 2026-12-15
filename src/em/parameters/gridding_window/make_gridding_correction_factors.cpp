// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/parameters/gridding_window/make_gridding_correction_factors.hpp> // editorconfig-checker-disable-line

#include <em/parameters/gridding_window/gridding_window_transform.hpp>

namespace rexlib
{
namespace em
{

std::vector<double> make_gridding_correction_factors(
	const gridding_window &window,
	std::size_t grid_extent,
	std::size_t extent
)
{
	const gridding_window_transform transform(window);
	const auto grid = static_cast<double>(grid_extent);
	const std::size_t origin = extent / 2;

	std::vector<double> factors(extent);
	for (std::size_t i = 0; i < extent; ++i)
	{
		const auto offset =
			static_cast<double>(i) - static_cast<double>(origin);
		factors[i] = 1.0 / transform.evaluate(offset / grid);
	}

	return factors;
}

} // namespace em
} // namespace rexlib
