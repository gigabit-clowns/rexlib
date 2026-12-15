// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/programs/reconstruction/correct_gridding_3d/correct_gridding_3d_map_kernel.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <tuple>
#include <vector>

using namespace rexlib::cpu;

namespace
{

const std::vector<double> z_factors = { 0.5, 0.75, 1.0, 0.75 };
const std::vector<double> y_factors = { 0.9, 1.0, 0.8 };
const std::vector<double> x_factors = { 0.6, 0.7, 1.0, 0.7, 0.3 };

template <typename T>
const T* as_input(const std::vector<T> &values)
{
	return values.data();
}

std::array<const double*, 3> make_factors()
{
	return {{ z_factors.data(), y_factors.data(), x_factors.data() }};
}

double value_at(std::size_t i, std::size_t j, std::size_t k)
{
	return 1.0 + static_cast<double>(i * 100 + j * 10 + k);
}

double expected_at(std::size_t i, std::size_t j, std::size_t k)
{
	const auto factor = (z_factors[i] * y_factors[j]) * x_factors[k];
	return value_at(i, j, k) * factor;
}

} // anonymous namespace

TEST_CASE(
	"correct_gridding_3d_map_kernel should multiply a run along any axis by "
	"the factors of its elements",
	"[correct_gridding_3d_map_kernel]"
)
{
	const auto inner_axis = GENERATE(as<std::size_t>(), 0, 1, 2);
	const std::array<std::size_t, 3> extents = {{ 4, 3, 5 }};
	const correct_gridding_3d_map_kernel<double> kernel(make_factors());
	std::array<std::ptrdiff_t, 3> position = {{ 1, 2, 3 }};
	position[inner_axis] = 0;

	const auto count = extents[inner_axis];
	std::vector<double> volume(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		std::array<std::size_t, 3> at = {{ 1, 2, 3 }};
		at[inner_axis] = i;
		volume[i] = value_at(at[0], at[1], at[2]);
	}

	std::vector<double> results(count, -1.0);
	kernel(
		std::make_tuple(results.data(), as_input(volume)),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		count,
		multidimensional_index(3, inner_axis).rebased(position.data())
	);

	for (std::size_t i = 0; i < count; ++i)
	{
		std::array<std::size_t, 3> at = {{ 1, 2, 3 }};
		at[inner_axis] = i;
		CHECK( results[i] == expected_at(at[0], at[1], at[2]) );
	}
}

TEST_CASE(
	"correct_gridding_3d_map_kernel should start a run at any element",
	"[correct_gridding_3d_map_kernel]"
)
{
	const correct_gridding_3d_map_kernel<double> kernel(make_factors());
	const std::array<std::ptrdiff_t, 3> position = {{ 3, 1, 2 }};
	const std::vector<double> volume = {
		value_at(3, 1, 2), value_at(3, 1, 3), value_at(3, 1, 4)
	};

	std::vector<double> results(3, -1.0);
	kernel(
		std::make_tuple(results.data(), as_input(volume)),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		results.size(),
		multidimensional_index(3, 2).rebased(position.data())
	);

	CHECK( results[0] == expected_at(3, 1, 2) );
	CHECK( results[1] == expected_at(3, 1, 3) );
	CHECK( results[2] == expected_at(3, 1, 4) );
}

TEST_CASE(
	"correct_gridding_3d_map_kernel should read and write strided runs",
	"[correct_gridding_3d_map_kernel]"
)
{
	const correct_gridding_3d_map_kernel<float> kernel(make_factors());
	const std::array<std::ptrdiff_t, 3> position = {{ 0, 1, 0 }};
	std::vector<float> volume(15, -9.0F);
	for (std::size_t k = 0; k < 5; ++k)
	{
		volume[3 * k] = static_cast<float>(value_at(0, 1, k));
	}

	std::vector<float> results(10, -1.0F);
	kernel(
		std::make_tuple(results.data(), as_input(volume)),
		std::make_tuple(std::ptrdiff_t(2), std::ptrdiff_t(3)),
		5,
		multidimensional_index(3, 2).rebased(position.data())
	);

	for (std::size_t k = 0; k < 5; ++k)
	{
		CHECK(
			results[2 * k] == static_cast<float>(
				static_cast<double>(static_cast<float>(value_at(0, 1, k))) *
				((z_factors[0] * y_factors[1]) * x_factors[k])
			)
		);
		CHECK( results[2 * k + 1] == -1.0F );
	}
}

TEST_CASE(
	"correct_gridding_3d_map_kernel should give the same bits along every "
	"axis",
	"[correct_gridding_3d_map_kernel]"
)
{
	const correct_gridding_3d_map_kernel<float> kernel(make_factors());
	const float value = 7.3F;

	std::array<float, 3> results{};
	for (std::size_t axis = 0; axis < 3; ++axis)
	{
		const std::array<std::ptrdiff_t, 3> position = {{ 2, 2, 4 }};
		kernel(
			std::make_tuple(&results[axis], &value),
			std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
			1,
			multidimensional_index(3, axis).rebased(position.data())
		);
	}

	CHECK( results[0] == results[2] );
	CHECK( results[1] == results[2] );
}

TEST_CASE(
	"correct_gridding_3d_map_kernel should give an infinity where a factor "
	"is infinite",
	"[correct_gridding_3d_map_kernel]"
)
{
	const std::vector<double> infinite = {
		std::numeric_limits<double>::infinity()
	};
	const std::array<const double*, 3> factors = {{
		infinite.data(), infinite.data(), infinite.data()
	}};
	const correct_gridding_3d_map_kernel<double> kernel(factors);
	const std::array<std::ptrdiff_t, 3> position = {{ 0, 0, 0 }};
	const double value = 2.0;

	double result = 0.0;
	kernel(
		std::make_tuple(&result, &value),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		1,
		multidimensional_index(3, 2).rebased(position.data())
	);

	CHECK( std::isinf(result) );
}

TEST_CASE(
	"correct_gridding_3d_map_kernel should give not a number for 0 where a "
	"factor is infinite",
	"[correct_gridding_3d_map_kernel]"
)
{
	const std::vector<double> one = { 1.0 };
	const std::vector<double> infinite = {
		std::numeric_limits<double>::infinity()
	};
	const std::array<const double*, 3> factors = {{
		one.data(), infinite.data(), one.data()
	}};
	const correct_gridding_3d_map_kernel<float> kernel(factors);
	const std::array<std::ptrdiff_t, 3> position = {{ 0, 0, 0 }};
	const float value = 0.0F;

	float result = 0.0F;
	kernel(
		std::make_tuple(&result, &value),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		1,
		multidimensional_index(3, 2).rebased(position.data())
	);

	CHECK( std::isnan(result) );
}
