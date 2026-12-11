// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../test_fixture.hpp"
#include "reduction_lines.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/functional/creation.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using rexlib::cuda::measure_reduction_lines;

namespace
{

/// A contiguous array of floats or of complex floats in host memory.
array make_floats(
	const std::vector<std::size_t> &extents,
	numerical_type type,
	const std::vector<float> &values,
	const execution_context &context
)
{
	auto result = empty(
		make_contiguous_array_descriptor(make_span(extents), type),
		memory_resource_affinity::host,
		context
	);
	if (!values.empty())
	{
		std::memcpy(
			get_host_data(array_ref(result)),
			values.data(),
			values.size() * sizeof(float)
		);
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"measure_reduction_lines should measure each line along the axes "
	"reduced, in row-major order over the axes kept",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto nan = std::numeric_limits<float>::quiet_NaN();
	const auto input = make_floats(
		{ 2, 3 },
		numerical_type::float32,
		{ 1.0F, -2.0F, nan, 0.5F, 3.0F, 4.0F },
		fixture.get_cpu_context()
	);
	const std::vector<std::size_t> rows = { 1 };
	const std::vector<std::size_t> columns = { 0 };

	const auto by_row =
		measure_reduction_lines(const_array_ref(input), make_span(rows));
	const auto by_column =
		measure_reduction_lines(const_array_ref(input), make_span(columns));

	REQUIRE( by_row.size() == 2 );
	CHECK( by_row[0].count == 3 );
	CHECK( by_row[0].magnitudes[0] == 3.0 );
	CHECK( by_row[0].sums[0] == -1.0 );
	CHECK( by_row[0].are_whole[0] );
	CHECK( by_row[1].magnitudes[0] == 7.5 );
	CHECK( by_row[1].sums[0] == 7.5 );
	CHECK_FALSE( by_row[1].are_whole[0] );
	CHECK( by_row[1].magnitudes[1] == 0.0 );

	REQUIRE( by_column.size() == 3 );
	CHECK( by_column[0].count == 2 );
	CHECK( by_column[0].sums[0] == 1.5 );
	CHECK( by_column[1].sums[0] == 1.0 );
	CHECK( by_column[1].magnitudes[0] == 5.0 );
	CHECK( by_column[2].sums[0] == 4.0 );
}

TEST_CASE(
	"measure_reduction_lines should measure the parts of a complex array "
	"each on its own",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto infinity = std::numeric_limits<float>::infinity();
	const auto input = make_floats(
		{ 2 },
		numerical_type::complex_float32,
		{ 1.0F, -0.5F, -3.0F, infinity },
		fixture.get_cpu_context()
	);
	const std::vector<std::size_t> axes = { 0 };

	const auto lines =
		measure_reduction_lines(const_array_ref(input), make_span(axes));

	REQUIRE( lines.size() == 1 );
	CHECK( lines[0].count == 2 );
	CHECK( lines[0].magnitudes[0] == 4.0 );
	CHECK( lines[0].sums[0] == -2.0 );
	CHECK( lines[0].are_whole[0] );
	CHECK( lines[0].magnitudes[1] == 0.5 );
	CHECK_FALSE( lines[0].are_whole[1] );
}

TEST_CASE(
	"measure_reduction_lines should give empty lines along axes without "
	"elements, and no line when nothing is kept",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto input = make_floats(
		{ 3, 0 },
		numerical_type::float32,
		{},
		fixture.get_cpu_context()
	);
	const std::vector<std::size_t> rows = { 1 };
	const std::vector<std::size_t> columns = { 0 };

	const auto by_row =
		measure_reduction_lines(const_array_ref(input), make_span(rows));
	const auto by_column =
		measure_reduction_lines(const_array_ref(input), make_span(columns));

	REQUIRE( by_row.size() == 3 );
	CHECK( by_row[2].count == 0 );
	CHECK( by_column.empty() );
}

TEST_CASE(
	"measure_reduction_lines should read integers as the doubles they "
	"convert to, and refuse axes out of range",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const std::vector<std::int64_t> values = {
		-3,
		(std::int64_t(1) << 60) + 1,
	};
	auto integers = empty(
		make_contiguous_array_descriptor(
			make_span(std::vector<std::size_t>{ 2 }),
			numerical_type::int64
		),
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);
	std::memcpy(
		get_host_data(array_ref(integers)),
		values.data(),
		values.size() * sizeof(std::int64_t)
	);
	const auto reals = make_floats(
		{ 2 },
		numerical_type::float32,
		{ 1.0F, 2.0F },
		fixture.get_cpu_context()
	);
	const std::vector<std::size_t> first = { 0 };
	const std::vector<std::size_t> second = { 1 };

	const auto lines =
		measure_reduction_lines(const_array_ref(integers), make_span(first));
	REQUIRE( lines.size() == 1 );
	CHECK( lines[0].count == 2 );
	CHECK( lines[0].magnitudes[0] == 3.0 + std::ldexp(1.0, 60) );
	CHECK( lines[0].are_whole[0] );
	CHECK_THROWS_AS(
		measure_reduction_lines(const_array_ref(reals), make_span(second)),
		std::invalid_argument
	);
}

TEST_CASE(
	"measure_product_lines should keep the logarithms of the moduli above "
	"and below one, and mark zeros and non-finite elements",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto infinity = std::numeric_limits<float>::infinity();
	// Rows reduced along axis 1: { 8, 0.25, -2 }, { 0, inf, 1 }.
	const auto reals = make_floats(
		{ 2, 3 },
		numerical_type::float32,
		{ 8.0F, 0.25F, -2.0F, 0.0F, infinity, 1.0F },
		fixture.get_cpu_context()
	);
	// The moduli of 3 + 4i and 0.6 - 0.8i, 5 and 1.
	const auto complexes = make_floats(
		{ 2 },
		numerical_type::complex_float32,
		{ 3.0F, 4.0F, 0.6F, -0.8F },
		fixture.get_cpu_context()
	);
	const std::vector<std::size_t> rows = { 1 };
	const std::vector<std::size_t> all = { 0 };

	const auto by_row =
		cuda::measure_product_lines(const_array_ref(reals), make_span(rows));
	const auto complex =
		cuda::measure_product_lines(const_array_ref(complexes), make_span(all));

	REQUIRE( by_row.size() == 2 );
	CHECK( by_row[0].count == 3 );
	CHECK( by_row[0].log2_largest == 4.0 );
	CHECK( by_row[0].log2_smallest == -2.0 );
	CHECK( by_row[0].log2_modulus == 2.0 );
	CHECK_FALSE( by_row[0].has_zero );
	CHECK_FALSE( by_row[0].has_non_finite );
	CHECK( by_row[1].has_zero );
	CHECK( by_row[1].has_non_finite );
	CHECK( by_row[1].log2_modulus == 0.0 );
	REQUIRE( complex.size() == 1 );
	CHECK( std::abs(complex[0].log2_modulus - std::log2(5.0)) < 1e-6 );
}
