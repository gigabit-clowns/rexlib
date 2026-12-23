// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../fixtures/benchmark_context.hpp"
#include "../../fixtures/make_array.hpp"
#include "../../fixtures/measure.hpp"

#include <rexlib/em/functional/projection.hpp>

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <random>
#include <sstream>
#include <vector>

using namespace rexlib;

namespace
{

using extent_list_type = std::vector<std::size_t>;

/**
 * @brief A random half spectrum of a volume of an extent.
 */
array make_volume(const execution_context &context, std::size_t extent)
{
	std::mt19937 engine(61);
	std::uniform_real_distribution<float> unit(-1.0F, 1.0F);
	std::vector<std::complex<float>> values(
		extent * extent * (extent / 2 + 1)
	);
	for (auto &value : values)
	{
		value = std::complex<float>(unit(engine), unit(engine));
	}
	return make_array(
		context, { extent, extent, extent / 2 + 1 }, values
	);
}

/**
 * @brief Transforms with uniformly drawn rotations and no translation.
 */
array make_transforms(const execution_context &context, std::size_t batch)
{
	std::mt19937 engine(67);
	std::normal_distribution<double> normal;
	std::vector<float> transforms;
	for (std::size_t b = 0; b < batch; ++b)
	{
		double w = normal(engine);
		double x = normal(engine);
		double y = normal(engine);
		double z = normal(engine);
		const auto norm = std::sqrt(w * w + x * x + y * y + z * z);
		w /= norm;
		x /= norm;
		y /= norm;
		z /= norm;
		const std::array<double, 12> rows = {{
			1 - 2 * (y * y + z * z), 2 * (x * y - w * z),
			2 * (x * z + w * y), 0,
			2 * (x * y + w * z), 1 - 2 * (x * x + z * z),
			2 * (y * z - w * x), 0,
			2 * (x * z - w * y), 2 * (y * z + w * x),
			1 - 2 * (x * x + y * y), 0
		}};
		for (const auto value : rows)
		{
			transforms.push_back(static_cast<float>(value));
		}
	}
	return make_array(context, { batch, 3, 4 }, transforms);
}

/**
 * @brief Benchmark the extraction of a batch of slices of extent n from a
 * volume padded twice, into the same output.
 */
void benchmark_extraction(
	const execution_context &context,
	const array &volume,
	std::size_t n,
	std::size_t batch,
	const em::gridding_window &window
)
{
	const auto h = n / 2 + 1;
	const auto transforms = make_transforms(context, batch);
	const auto radial =
		make_array(context, { h }, std::vector<float>(h, 1.0F));
	auto slices =
		em::extract_slices(volume, transforms, radial, n, window, context);

	std::ostringstream name;
	name << "extract_slices, n = " << n << ", N = " << 2 * n
		<< ", B = " << batch << ", " << window.get_profile();
	measure(name.str(), [&]
	{
		return em::extract_slices(
			volume, transforms, radial, n, window, context, &slices
		);
	});
}

/**
 * @brief One section per extraction of the grid, each extracting once.
 */
void extract_grid_once(const execution_context &context)
{
	const std::size_t batch = 64;
	for (const std::size_t n : { 64u, 128u })
	{
		for (const auto &window : {
			em::gridding_window::linear(),
			em::gridding_window::kaiser_bessel(2.0, 9.0)
		})
		{
			DYNAMIC_SECTION(
				"extract_slices, n = " << n << ", N = " << 2 * n
				<< ", B = " << batch << ", " << window.get_profile()
			)
			{
				const auto h = n / 2 + 1;
				const auto volume = make_volume(context, 2 * n);
				const auto transforms = make_transforms(context, batch);
				const auto radial = make_array(
					context, { h }, std::vector<float>(h, 1.0F)
				);
				const auto slices = em::extract_slices(
					volume, transforms, radial, n, window, context
				);
				wait_for(slices);
			}
		}
	}
}

} // anonymous namespace

TEST_CASE(
	"slice extraction over the typical sizes, from a volume padded twice",
	"[projection]"
)
{
	const auto context = make_benchmark_context();
	for (const std::size_t n : { 64u, 128u, 256u })
	{
		const auto volume = make_volume(context, 2 * n);
		for (const std::size_t batch : { 64u, 256u })
		{
			for (const auto &window : {
				em::gridding_window::linear(),
				em::gridding_window::kaiser_bessel(2.0, 9.0)
			})
			{
				benchmark_extraction(context, volume, n, batch, window);
			}
		}
	}
}

TEST_CASE(
	"slice extraction of one slice, its rows spread over the threads",
	"[projection]"
)
{
	const auto context = make_benchmark_context();
	const std::size_t n = 256;
	const auto volume = make_volume(context, 2 * n);
	benchmark_extraction(
		context, volume, n, 1, em::gridding_window::linear()
	);
}

TEST_CASE(
	"slice extraction of a fixed amount of work, one call per section",
	"[.slice_extraction_fixed_work]"
)
{
	// One extraction per section, which -c selects.
	const auto context = make_benchmark_context();
	extract_grid_once(context);
}
