// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../fixtures/benchmark_context.hpp"
#include "../../fixtures/make_array.hpp"
#include "../../fixtures/measure.hpp"

#include <rexlib/em/functional/preprocessing.hpp>

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/functional/creation.hpp>

#include <cstddef>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace rexlib;

namespace
{

using extent_list_type = std::vector<std::size_t>;

std::size_t count_of(const extent_list_type &extents)
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}
	return result;
}

/**
 * @brief An array of uniform random values in [-1, 1].
 */
template <typename T>
array make_random(
	const execution_context &context,
	const extent_list_type &extents,
	unsigned seed
)
{
	std::vector<T> values(count_of(extents));
	std::mt19937 engine(seed);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	for (std::size_t i = 0; i < count_of(extents); ++i)
	{
		values[i] = static_cast<T>(unit(engine));
	}
	return make_array(context, extents, values);
}

std::string describe(const extent_list_type &extents)
{
	std::ostringstream oss;
	for (std::size_t i = 0; i < extents.size(); ++i)
	{
		oss << (i ? "x" : " ") << extents[i];
	}
	return oss.str();
}

} // anonymous namespace

TEST_CASE(
	"background standardization of a stack of particles and of a micrograph",
	"[preprocessing]"
)
{
	const auto context = make_benchmark_context();
	const std::vector<extent_list_type> shapes = {
		{ 256, 128, 128 },
		{ 2048, 2048 }
	};
	for (const auto &shape : shapes)
	{
		const auto images = make_random<float>(context, shape, 61);
		const auto key = zeros(
			array_descriptor(
				strided_layout::make_contiguous_layout(
					span<const std::size_t>()
				),
				numerical_type::uint64
			),
			memory_resource_affinity::device,
			context
		);
		const auto radius = 0.4 * static_cast<double>(shape.back());
		array result;
		measure("standardize_background_2d" + describe(shape), [&]
		{
			return em::standardize_background_2d(
				images,
				key,
				radius,
				-3,
				3,
				context,
				&result
			);
		});
	}
}
