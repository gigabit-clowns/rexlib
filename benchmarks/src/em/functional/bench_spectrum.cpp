// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../fixtures/benchmark_context.hpp"
#include "../../fixtures/make_array.hpp"
#include "../../fixtures/measure.hpp"

#include <rexlib/em/functional/spectrum.hpp>

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/ndarray/array.hpp>

#include <complex>
#include <cstddef>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace rexlib;

namespace
{

using extent_list_type = std::vector<std::size_t>;

std::string describe(const extent_list_type &extents)
{
	std::ostringstream oss;
	for (std::size_t i = 0; i < extents.size(); ++i)
	{
		oss << (i ? "x" : " ") << extents[i];
	}
	return oss.str();
}

/**
 * @brief An array of real values drawn uniformly from an interval.
 */
template <typename T>
array make_uniform(
	const execution_context &context,
	const extent_list_type &extents,
	float low,
	float high
)
{
	std::size_t count = 1;
	for (const auto extent : extents)
	{
		count *= extent;
	}

	std::vector<T> values(count);
	std::mt19937 engine(83);
	std::uniform_real_distribution<float> distribution(low, high);
	for (std::size_t i = 0; i < count; ++i)
	{
		values[i] = T(distribution(engine));
	}
	return make_array(context, extents, values);
}

} // anonymous namespace

TEST_CASE(
	"Translation of a stack of particles, each by its shift, and of a "
	"particle by many shifts",
	"[spectrum]"
)
{
	const auto context = make_benchmark_context();

	for (const auto &shape : std::vector<extent_list_type>{
		{ 4096, 128 },
		{ 256, 512 }
	})
	{
		const auto count = shape[0];
		const auto n = shape[1];
		const auto spectra = make_uniform<std::complex<float>>(
			context, { count, n, n / 2 + 1 }, -1.0F, 1.0F
		);
		const auto shifts =
			make_uniform<float>(context, { count, 2 }, -8.0F, 8.0F);
		array result;
		measure("translate_half_spectrum_2d" + describe(shape), [&]
		{
			return em::translate_half_spectrum_2d(
				spectra,
				shifts,
				context,
				&result
			);
		});
	}

	const std::size_t n = 128;
	const auto spectrum = make_uniform<std::complex<float>>(
		context, { n, n / 2 + 1 }, -1.0F, 1.0F
	);
	const auto shifts =
		make_uniform<float>(context, { 4096, 2 }, -8.0F, 8.0F);
	array result;
	measure("translate_half_spectrum_2d 1x128 by 4096 shifts", [&]
	{
		return em::translate_half_spectrum_2d(
			spectrum,
			shifts,
			context,
			&result
		);
	});
}

TEST_CASE(
	"Resizing of a stack of half spectra and of one large half spectrum to "
	"other extents",
	"[spectrum]"
)
{
	const auto context = make_benchmark_context();

	// The spectra of each case: how many, their extent and the extent they
	// are resized to.
	for (const auto &shape : std::vector<extent_list_type>{
		{ 256, 256, 64 },
		{ 256, 64, 256 },
		{ 256, 256, 256 },
		{ 1, 4096, 1024 },
		{ 1, 1024, 4096 }
	})
	{
		const auto count = shape[0];
		const auto n = shape[1];
		const auto extent = shape[2];
		const auto spectra = make_uniform<std::complex<float>>(
			context, { count, n, n / 2 + 1 }, -1.0F, 1.0F
		);
		array result;
		const auto name = "resize_half_spectrum_2d" + describe({ count, n }) +
			" to " + std::to_string(extent);
		measure(name, [&]
		{
			return em::resize_half_spectrum_2d(
				spectra,
				extent,
				context,
				&result
			);
		});
	}
}

TEST_CASE(
	"Resizing of the half spectrum of a volume to other extents",
	"[spectrum]"
)
{
	const auto context = make_benchmark_context();

	// The extent of each spectrum and the extent it is resized to.
	for (const auto &shape : std::vector<extent_list_type>{
		{ 256, 128 },
		{ 128, 256 },
		{ 256, 256 }
	})
	{
		const auto n = shape[0];
		const auto extent = shape[1];
		const auto spectrum = make_uniform<std::complex<float>>(
			context, { n, n, n / 2 + 1 }, -1.0F, 1.0F
		);
		array result;
		const auto name = "resize_half_spectrum_3d" + describe({ n }) +
			" to " + std::to_string(extent);
		measure(name, [&]
		{
			return em::resize_half_spectrum_3d(
				spectrum,
				extent,
				context,
				&result
			);
		});
	}
}
