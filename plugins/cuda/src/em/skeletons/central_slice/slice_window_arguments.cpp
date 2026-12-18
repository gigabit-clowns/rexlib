// SPDX-License-Identifier: GPL-3.0-only

#include "slice_window_arguments.hpp"
#include "slice_extraction_keys.hpp"

#include "../../../dispatch/find_device_table.hpp"
#include "../../../hardware/device_table.hpp"

#include <rexlib/em/parameters/gridding_window/make_kaiser_bessel_table.hpp> // editorconfig-checker-disable-line

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cuda
{

namespace
{

template <typename T>
std::vector<T> convert(const std::vector<double> &values)
{
	std::vector<T> result(values.size());
	std::transform(
		values.begin(),
		values.end(),
		result.begin(),
		[] (double value) { return static_cast<T>(value); }
	);
	return result;
}

} // anonymous namespace

std::size_t get_window_tap_count(const em::gridding_window &window)
{
	switch (window.get_profile())
	{
	case em::gridding_profile::box:
		return 1;
	case em::gridding_profile::triangle:
		return 2;
	case em::gridding_profile::kaiser_bessel:
	default:
		// As kaiser_bessel_table::get_tap_count.
		return static_cast<std::size_t>(
			std::ceil(2.0 * window.get_half_width())
		);
	}
}

device_slice_window make_device_slice_window(
	const em::gridding_window &window,
	numerical_type real_type,
	program_cache *cache,
	int ordinal
)
{
	device_slice_window result{ { nullptr, 0, 0.0, 0.0 }, nullptr };
	if (window.get_profile() != em::gridding_profile::kaiser_bessel)
	{
		return result;
	}

	const auto table = em::make_kaiser_bessel_table(
		window.get_half_width(),
		window.get_shape()
	);
	auto key = std::make_unique<kaiser_bessel_table_key>(
		ordinal,
		window.get_half_width(),
		window.get_shape(),
		real_type
	);
	result.table = real_type == numerical_type::float32
		? find_device_table<float>(
			cache,
			std::move(key),
			ordinal,
			[&table] { return convert<float>(table.get_values()); }
		)
		: find_device_table<double>(
			cache,
			std::move(key),
			ordinal,
			[&table] { return table.get_values(); }
		);

	result.arguments.window_table = result.table->get_data();
	result.arguments.step_count = table.get_step_count();
	result.arguments.scale = table.get_scale();
	result.arguments.half_width = table.get_half_width();
	return result;
}

} // namespace cuda
} // namespace rexlib
