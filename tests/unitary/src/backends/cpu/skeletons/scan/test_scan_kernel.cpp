// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/scan/scan_kernel.hpp>

#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

using sum_scan = scan_kernel<portable::sum_reducer>;

// Scan a contiguous line.
template <typename T>
std::vector<T> scan(const std::vector<T> &values)
{
	std::vector<T> result(values.size());
	sum_scan().scan_line(
		result.data(),
		1,
		values.data(),
		1,
		values.size()
	);
	return result;
}

// Scan a contiguous line one element at a time.
template <typename T>
std::vector<T> scan_by_steps(const std::vector<T> &values)
{
	const sum_scan kernel{};
	std::vector<T> result(values.size());
	kernel.seed(&result[0], &values[0]);
	for (std::size_t i = 1; i < values.size(); ++i)
	{
		kernel.step(&result[i], &result[i - 1], &values[i]);
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"scan_kernel should seed a scan with the first value as it is",
	"[scan_kernel]"
)
{
	const double value = -0.0;
	double result = 1.0;

	sum_scan().seed(&result, &value);

	CHECK( result == 0.0 );
	CHECK( std::signbit(result) );
}

TEST_CASE(
	"scan_kernel should fold the element before with the value",
	"[scan_kernel]"
)
{
	const float previous = 2.5F;
	const float value = 4.0F;
	float result = 0.0F;

	sum_scan().step(&result, &previous, &value);

	CHECK( result == 6.5F );
}

TEST_CASE(
	"scan_kernel should give every partial result along a line",
	"[scan_kernel]"
)
{
	CHECK(
		scan(std::vector<double>{ 1.0, 2.0, 4.0, -8.0 }) ==
		std::vector<double>{ 1.0, 3.0, 7.0, -1.0 }
	);
	CHECK( scan(std::vector<float>{ 5.0F }) == std::vector<float>{ 5.0F } );
	CHECK( scan(std::vector<float>{}).empty() );
}

TEST_CASE(
	"scan_kernel should wrap integers",
	"[scan_kernel]"
)
{
	CHECK(
		scan(std::vector<std::uint8_t>{ 200, 100, 100 }) ==
		std::vector<std::uint8_t>{ 200, 44, 144 }
	);
}

TEST_CASE(
	"scan_kernel should fold in the element type of the result",
	"[scan_kernel]"
)
{
	// Half precision holds every other integer from 2048 on, so adding one
	// to the stored 2048 gives 2048 again.
	const std::vector<float16_t> values = { 2048.0F, 1.0F, 1.0F, 1.0F };

	const auto result = scan(values);

	for (const auto &element : result)
	{
		CHECK( load(&element) == 2048.0F );
	}
}

TEST_CASE(
	"scan_kernel should follow the strides of a line",
	"[scan_kernel]"
)
{
	const std::vector<double> values = { 1.0, 9.0, 2.0, 9.0, 4.0 };
	std::vector<double> result(3, -1.0);

	sum_scan().scan_line(&result[2], -1, values.data(), 2, 3);

	CHECK( result == std::vector<double>{ 7.0, 3.0, 1.0 } );
}

TEST_CASE(
	"scan_kernel should repeat a value that does not advance",
	"[scan_kernel]"
)
{
	const double value = 1.5;
	std::vector<double> result(3, -1.0);

	sum_scan().scan_line(result.data(), 1, &value, 0, 3);

	CHECK( result == std::vector<double>{ 1.5, 3.0, 4.5 } );
}

TEST_CASE(
	"scan_kernel should scan a line onto itself",
	"[scan_kernel]"
)
{
	std::vector<double> values = { 1.0, 2.0, 4.0 };

	sum_scan().scan_line(values.data(), 1, values.data(), 1, 3);

	CHECK( values == std::vector<double>{ 1.0, 3.0, 7.0 } );
}

TEST_CASE(
	"scan_kernel should compute the same elements a line or a step at a "
	"time",
	"[scan_kernel]"
)
{
	std::vector<float> singles;
	std::vector<float16_t> halves;
	for (std::size_t i = 0; i < 200; ++i)
	{
		const auto value =
			static_cast<float>((i * 37) % 101) / 7.0F - 5.0F;
		singles.push_back(value);
		halves.emplace_back(value);
	}

	CHECK( scan(singles) == scan_by_steps(singles) );

	const auto by_line = scan(halves);
	const auto by_steps = scan_by_steps(halves);
	for (std::size_t i = 0; i < halves.size(); ++i)
	{
		CHECK( load(&by_line[i]) == load(&by_steps[i]) );
	}
}
