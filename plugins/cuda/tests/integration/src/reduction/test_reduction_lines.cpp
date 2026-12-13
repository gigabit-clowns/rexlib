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

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using rexlib::cuda::matrix_product_form;
using rexlib::cuda::measure_cross_lines;
using rexlib::cuda::measure_matrix_product_lines;
using rexlib::cuda::measure_reduction_lines;
using rexlib::cuda::measure_vecdot_lines;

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
	CHECK( by_row[0].squares[0] == 5.0 );
	CHECK( by_row[0].are_whole[0] );
	CHECK( by_row[1].magnitudes[0] == 7.5 );
	CHECK( by_row[1].sums[0] == 7.5 );
	CHECK( by_row[1].squares[0] == 25.25 );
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
	CHECK( lines[0].squares[0] == 10.0 );
	CHECK( lines[0].magnitudes[1] == 0.5 );
	CHECK( lines[0].squares[1] == 0.25 );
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

TEST_CASE(
	"measure_logsumexp_lines should keep the sum and the spread of the "
	"exponentials relative to the largest finite element, in any order",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto infinity = std::numeric_limits<float>::infinity();
	const auto nan = std::numeric_limits<float>::quiet_NaN();
	// Rows reduced along axis 1: ascending, descending, with -inf, with a
	// NaN and +inf, and all -inf.
	const auto input = make_floats(
		{ 5, 3 },
		numerical_type::float32,
		{
			1.0F, 2.0F, 3.0F,
			3.0F, 2.0F, 1.0F,
			-infinity, 3.0F, 1.0F,
			nan, infinity, 1.0F,
			-infinity, -infinity, -infinity
		},
		fixture.get_cpu_context()
	);
	const std::vector<std::size_t> rows = { 1 };

	const auto lines =
		cuda::measure_logsumexp_lines(const_array_ref(input), make_span(rows));
	// The two ends of float64, whose difference overflows a double, either
	// way round.
	auto ends = empty(
		make_contiguous_array_descriptor(
			make_span(std::vector<std::size_t>{ 3 }),
			numerical_type::float64
		),
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);
	const double ends_values[] = {
		-std::numeric_limits<double>::max(),
		std::numeric_limits<double>::max(),
		-std::numeric_limits<double>::max()
	};
	std::memcpy(
		get_host_data(array_ref(ends)),
		ends_values,
		sizeof(ends_values)
	);
	const std::vector<std::size_t> all = { 0 };
	const auto ends_lines =
		cuda::measure_logsumexp_lines(const_array_ref(ends), make_span(all));

	const auto total = 1.0 + std::exp(-1.0) + std::exp(-2.0);
	const auto spread = std::exp(-1.0) + 2.0 * std::exp(-2.0);
	REQUIRE( lines.size() == 5 );
	for (std::size_t row = 0; row < 2; ++row)
	{
		CHECK( lines[row].count == 3 );
		CHECK( lines[row].finite_count == 3 );
		CHECK( lines[row].largest == 3.0 );
		CHECK( std::abs(lines[row].total - total) < 1e-15 );
		CHECK( std::abs(lines[row].spread - spread) < 1e-15 );
	}
	CHECK( lines[2].finite_count == 2 );
	CHECK( lines[2].largest == 3.0 );
	CHECK( std::abs(lines[2].total - (1.0 + std::exp(-2.0))) < 1e-15 );
	CHECK( lines[3].has_nan );
	CHECK( lines[3].has_positive_infinity );
	CHECK( lines[4].count == 3 );
	CHECK( lines[4].finite_count == 0 );
	CHECK_FALSE( lines[4].has_positive_infinity );
	CHECK( lines[4].largest == -std::numeric_limits<double>::infinity() );
	REQUIRE( ends_lines.size() == 1 );
	CHECK( ends_lines[0].total == 1.0 );
	CHECK( ends_lines[0].largest == std::numeric_limits<double>::max() );
	CHECK( ends_lines[0].spread == 0.0 );
}

TEST_CASE(
	"measure_logsumexp_lines should refuse a type that is not real floating "
	"point",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto input = make_floats(
		{ 1 },
		numerical_type::complex_float32,
		{ 1.0F, 0.0F },
		fixture.get_cpu_context()
	);
	const std::vector<std::size_t> all = { 0 };

	CHECK_THROWS_AS(
		cuda::measure_logsumexp_lines(const_array_ref(input), make_span(all)),
		std::invalid_argument
	);
}

TEST_CASE(
	"measure_vecdot_lines should measure the products along the axis, "
	"broadcasting the other axes",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const auto left = make_floats(
		{ 2, 3 },
		numerical_type::float32,
		{ 1.0F, -2.0F, 0.5F, 3.0F, 4.0F, -1.0F },
		context
	);
	const auto right = make_floats(
		{ 3 },
		numerical_type::float32,
		{ 2.0F, 0.25F, -4.0F },
		context
	);

	// Along the last axis, against a vector: one line per row.
	const auto rows =
		measure_vecdot_lines(const_array_ref(left), const_array_ref(right), 1);
	// Along the first axis, the vector broadcast over it: one line per
	// column, of two pairs.
	const auto columns = measure_vecdot_lines(
		const_array_ref(left),
		const_array_ref(make_floats(
			{ 1, 3 },
			numerical_type::float32,
			{ 2.0F, 0.25F, -4.0F },
			context
		)),
		0
	);

	REQUIRE( rows.size() == 2 );
	CHECK( rows[0].count == 3 );
	CHECK( rows[0].magnitudes[0] == 2.0 + 0.5 + 2.0 );
	CHECK( rows[0].sums[0] == 2.0 - 0.5 - 2.0 );
	CHECK_FALSE( rows[0].are_whole[0] );
	CHECK( rows[1].magnitudes[0] == 6.0 + 1.0 + 4.0 );
	CHECK( rows[1].sums[0] == 6.0 + 1.0 + 4.0 );
	CHECK( rows[1].are_whole[0] );
	REQUIRE( columns.size() == 3 );
	CHECK( columns[0].count == 2 );
	CHECK( columns[0].magnitudes[0] == 2.0 + 6.0 );
	CHECK( columns[2].sums[0] == -2.0 + 4.0 );
}

TEST_CASE(
	"measure_vecdot_lines should measure the four products of complex "
	"pairs, the first conjugated",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	// (1 + 2i) and (3 + 4i): conj(x)·y = (3 + 8) + (4 - 6)i.
	const auto left = make_floats(
		{ 1 },
		numerical_type::complex_float32,
		{ 1.0F, 2.0F },
		context
	);
	const auto right = make_floats(
		{ 1 },
		numerical_type::complex_float32,
		{ 3.0F, 4.0F },
		context
	);

	const auto lines =
		measure_vecdot_lines(const_array_ref(left), const_array_ref(right), 0);

	REQUIRE( lines.size() == 1 );
	CHECK( lines[0].count == 1 );
	CHECK( lines[0].magnitudes[0] == 3.0 + 8.0 );
	CHECK( lines[0].sums[0] == 11.0 );
	CHECK( lines[0].magnitudes[1] == 4.0 + 6.0 );
	CHECK( lines[0].sums[1] == -2.0 );
}

TEST_CASE(
	"measure_matrix_product_lines should pair each row of the left matrix "
	"with each column of the right one",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const auto left = make_floats(
		{ 2, 3 },
		numerical_type::float32,
		{ 1.0F, 2.0F, 3.0F, 4.0F, -5.0F, 6.0F },
		context
	);
	const auto right = make_floats(
		{ 3, 2 },
		numerical_type::float32,
		{ 1.0F, 0.0F, 0.0F, 1.0F, 1.0F, 1.0F },
		context
	);

	const auto lines = measure_matrix_product_lines(
		const_array_ref(left),
		const_array_ref(right),
		matrix_product_form::matrix_matrix
	);

	REQUIRE( lines.size() == 4 );
	CHECK( lines[0].count == 3 );
	CHECK( lines[0].sums[0] == 1.0 + 3.0 );
	CHECK( lines[1].sums[0] == 2.0 + 3.0 );
	CHECK( lines[2].sums[0] == 4.0 + 6.0 );
	CHECK( lines[3].sums[0] == -5.0 + 6.0 );
	CHECK( lines[3].magnitudes[0] == 5.0 + 6.0 );
}

TEST_CASE(
	"measure_matrix_product_lines should broadcast the stacks of a matrix "
	"and a vector",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	// Two 2 by 2 matrices, each by one vector.
	const auto matrices = make_floats(
		{ 2, 2, 2 },
		numerical_type::float32,
		{ 1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F },
		context
	);
	const auto vector = make_floats(
		{ 2 },
		numerical_type::float32,
		{ 1.0F, -1.0F },
		context
	);

	const auto by_vector = measure_matrix_product_lines(
		const_array_ref(matrices),
		const_array_ref(vector),
		matrix_product_form::matrix_vector
	);
	const auto by_matrix = measure_matrix_product_lines(
		const_array_ref(vector),
		const_array_ref(matrices),
		matrix_product_form::vector_matrix
	);

	REQUIRE( by_vector.size() == 4 );
	CHECK( by_vector[0].count == 2 );
	CHECK( by_vector[0].sums[0] == 1.0 - 2.0 );
	CHECK( by_vector[3].sums[0] == 7.0 - 8.0 );
	REQUIRE( by_matrix.size() == 4 );
	CHECK( by_matrix[0].sums[0] == 1.0 - 3.0 );
	CHECK( by_matrix[3].sums[0] == 6.0 - 8.0 );
}

TEST_CASE(
	"measure_matrix_product_lines should conjugate the vector of vecmat "
	"alone",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	// (1 + 2i) and (3 + 4i).
	const auto x = make_floats(
		{ 1, 1 },
		numerical_type::complex_float32,
		{ 1.0F, 2.0F },
		context
	);
	const auto y = make_floats(
		{ 1, 1 },
		numerical_type::complex_float32,
		{ 3.0F, 4.0F },
		context
	);

	// x·y = (3 - 8) + (4 + 6)i.
	const auto plain = measure_matrix_product_lines(
		const_array_ref(x),
		const_array_ref(y),
		matrix_product_form::matrix_matrix
	);
	// conj(x)·y = (3 + 8) + (4 - 6)i.
	const auto conjugated = measure_matrix_product_lines(
		const_array_ref(make_floats(
			{ 1 },
			numerical_type::complex_float32,
			{ 1.0F, 2.0F },
			context
		)),
		const_array_ref(y),
		matrix_product_form::vector_matrix
	);

	REQUIRE( plain.size() == 1 );
	CHECK( plain[0].sums[0] == -5.0 );
	CHECK( plain[0].sums[1] == 10.0 );
	CHECK( plain[0].magnitudes[0] == 11.0 );
	REQUIRE( conjugated.size() == 1 );
	CHECK( conjugated[0].sums[0] == 11.0 );
	CHECK( conjugated[0].sums[1] == -2.0 );
}

TEST_CASE(
	"measure_vecdot_lines should leave out pairs that are not finite",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const auto infinity = std::numeric_limits<float>::infinity();
	const auto left = make_floats(
		{ 2 },
		numerical_type::float32,
		{ infinity, 2.0F },
		context
	);
	const auto right = make_floats(
		{ 2 },
		numerical_type::float32,
		{ 1.0F, 3.0F },
		context
	);

	const auto lines =
		measure_vecdot_lines(const_array_ref(left), const_array_ref(right), 0);

	REQUIRE( lines.size() == 1 );
	CHECK( lines[0].count == 2 );
	CHECK( lines[0].magnitudes[0] == 6.0 );
}

TEST_CASE(
	"measure_vecdot_lines should not count a product double rounds as whole",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	// (2^26 + 1/2)^2 = 2^52 + 2^26 + 1/4, which double rounds to a whole
	// number; 3 · 5 is whole and exact.
	auto pairs = empty(
		make_contiguous_array_descriptor(
			make_span(std::vector<std::size_t>{ 2, 1 }),
			numerical_type::float64
		),
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);
	auto others = empty(
		make_contiguous_array_descriptor(
			make_span(std::vector<std::size_t>{ 2, 1 }),
			numerical_type::float64
		),
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);
	const double half_whole = std::ldexp(1.0, 26) + 0.5;
	const double pair_values[] = { half_whole, 3.0 };
	const double other_values[] = { half_whole, 5.0 };
	std::memcpy(
		get_host_data(array_ref(pairs)),
		pair_values,
		sizeof(pair_values)
	);
	std::memcpy(
		get_host_data(array_ref(others)),
		other_values,
		sizeof(other_values)
	);

	const auto lines = measure_vecdot_lines(
		const_array_ref(pairs),
		const_array_ref(others),
		1
	);

	REQUIRE( lines.size() == 2 );
	CHECK_FALSE( lines[0].are_whole[0] );
	CHECK( lines[1].are_whole[0] );
	CHECK( lines[1].sums[0] == 15.0 );
}

TEST_CASE(
	"measure_vecdot_lines should not count a product that underflows to "
	"zero as whole",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	// The smallest subnormal squared underflows to 0 in double, and so does
	// the residue an FMA leaves; 0 · 5 is whole and exact.
	auto pairs = empty(
		make_contiguous_array_descriptor(
			make_span(std::vector<std::size_t>{ 2, 1 }),
			numerical_type::float64
		),
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);
	auto others = empty(
		make_contiguous_array_descriptor(
			make_span(std::vector<std::size_t>{ 2, 1 }),
			numerical_type::float64
		),
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);
	const double tiny = std::numeric_limits<double>::denorm_min();
	const double pair_values[] = { tiny, 0.0 };
	const double other_values[] = { tiny, 5.0 };
	std::memcpy(
		get_host_data(array_ref(pairs)),
		pair_values,
		sizeof(pair_values)
	);
	std::memcpy(
		get_host_data(array_ref(others)),
		other_values,
		sizeof(other_values)
	);

	const auto lines = measure_vecdot_lines(
		const_array_ref(pairs),
		const_array_ref(others),
		1
	);

	REQUIRE( lines.size() == 2 );
	CHECK_FALSE( lines[0].are_whole[0] );
	CHECK( lines[1].are_whole[0] );
}

TEST_CASE(
	"measure_vecdot_lines should reject arrays it cannot contract",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const auto pair = make_floats({ 2 }, numerical_type::float32, {}, context);
	const auto triple = make_floats({ 3 }, numerical_type::float32, {}, context);
	const auto complex_pair =
		make_floats({ 2 }, numerical_type::complex_float32, {}, context);

	CHECK_THROWS_AS(
		measure_vecdot_lines(const_array_ref(pair), const_array_ref(triple), 0),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		measure_vecdot_lines(
			const_array_ref(pair),
			const_array_ref(complex_pair),
			0
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		measure_vecdot_lines(const_array_ref(pair), const_array_ref(pair), 1),
		std::invalid_argument
	);
}

TEST_CASE(
	"list_line_elements should list every element in row-major order with "
	"the line it folds into",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto input = make_floats(
		{ 2, 3 },
		numerical_type::float32,
		{ 1.0F, -2.0F, 0.5F, 4.0F, 3.0F, -1.5F },
		fixture.get_cpu_context()
	);
	const std::vector<std::size_t> rows = { 1 };
	const std::vector<std::size_t> columns = { 0 };

	const auto by_row =
		cuda::list_line_elements(const_array_ref(input), make_span(rows));
	const auto by_column =
		cuda::list_line_elements(const_array_ref(input), make_span(columns));

	const std::vector<double> values = { 1.0, -2.0, 0.5, 4.0, 3.0, -1.5 };
	REQUIRE( by_row.size() == 6 );
	REQUIRE( by_column.size() == 6 );
	for (std::size_t i = 0; i < 6; ++i)
	{
		CHECK( by_row[i].value == values[i] );
		CHECK( by_row[i].line == i / 3 );
		CHECK( by_column[i].value == values[i] );
		CHECK( by_column[i].line == i % 3 );
	}
}

TEST_CASE(
	"list_line_elements should reject an array that is not of a real "
	"floating point type",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto input = make_floats(
		{ 2 },
		numerical_type::complex_float32,
		{},
		fixture.get_cpu_context()
	);
	const std::vector<std::size_t> axes = { 0 };

	CHECK_THROWS_AS(
		cuda::list_line_elements(const_array_ref(input), make_span(axes)),
		std::invalid_argument
	);
}

TEST_CASE(
	"walk_prefix_lines should give each element the line of the elements up "
	"to it along the axis",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto input = make_floats(
		{ 2, 2 },
		numerical_type::complex_float32,
		{ 1.0F, 2.0F, -3.0F, 0.5F, 4.0F, -1.0F, 0.25F, 6.0F },
		fixture.get_cpu_context()
	);

	std::vector<std::size_t> lines;
	std::vector<cuda::reduction_line> prefixes;
	std::vector<double> imaginaries;
	cuda::walk_prefix_lines(
		const_array_ref(input),
		0,
		[&] (
			std::size_t line,
			const cuda::reduction_line &prefix,
			const std::array<double, 2> &components
		)
		{
			lines.push_back(line);
			prefixes.push_back(prefix);
			imaginaries.push_back(components[1]);
		}
	);

	REQUIRE( prefixes.size() == 4 );
	CHECK( lines == std::vector<std::size_t>{ 0, 1, 0, 1 } );
	CHECK( imaginaries == std::vector<double>{ 2.0, 0.5, -1.0, 6.0 } );
	CHECK( prefixes[0].count == 1 );
	CHECK( prefixes[0].sums[0] == 1.0 );
	CHECK( prefixes[1].count == 1 );
	CHECK( prefixes[1].magnitudes[0] == 3.0 );
	CHECK( prefixes[2].count == 2 );
	CHECK( prefixes[2].sums[0] == 5.0 );
	CHECK( prefixes[2].sums[1] == 1.0 );
	CHECK( prefixes[2].magnitudes[1] == 3.0 );
	CHECK( prefixes[3].count == 2 );
	CHECK( prefixes[3].sums[0] == -2.75 );
	CHECK( prefixes[2].are_whole[1] );
	CHECK( !prefixes[3].are_whole[0] );
	CHECK( !prefixes[3].are_whole[1] );
}

TEST_CASE(
	"walk_prefix_lines should reject an axis out of range",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto input = make_floats(
		{ 2 },
		numerical_type::float32,
		{ 1.0F, 2.0F },
		fixture.get_cpu_context()
	);

	CHECK_THROWS_AS(
		cuda::walk_prefix_lines(
			const_array_ref(input),
			1,
			[] (
				std::size_t,
				const cuda::reduction_line&,
				const std::array<double, 2>&
			) {}
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"measure_cross_lines should measure the two pairs of each component, "
	"the second negated, broadcasting the other axes",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	// Two vectors against one: l = (1, 2, 3) and (0.5, -1, 2), r = (4, 5, 6).
	const auto left = make_floats(
		{ 2, 3 },
		numerical_type::float32,
		{ 1.0F, 2.0F, 3.0F, 0.5F, -1.0F, 2.0F },
		context
	);
	const auto right = make_floats(
		{ 3 },
		numerical_type::float32,
		{ 4.0F, 5.0F, 6.0F },
		context
	);

	const auto lines =
		measure_cross_lines(const_array_ref(left), const_array_ref(right), 1);

	REQUIRE( lines.size() == 6 );
	for (const auto &line : lines)
	{
		CHECK( line.count == 2 );
	}
	// Component 0 of the first: 2·6 − 3·5.
	CHECK( lines[0].magnitudes[0] == 12.0 + 15.0 );
	CHECK( lines[0].sums[0] == 12.0 - 15.0 );
	CHECK( lines[0].are_whole[0] );
	// Component 1 of the first: 3·4 − 1·6.
	CHECK( lines[1].sums[0] == 12.0 - 6.0 );
	// Component 2 of the first: 1·5 − 2·4.
	CHECK( lines[2].sums[0] == 5.0 - 8.0 );
	// Component 2 of the second: 0.5·5 − (−1)·4.
	CHECK( lines[5].magnitudes[0] == 2.5 + 4.0 );
	CHECK( lines[5].sums[0] == 2.5 + 4.0 );
	CHECK_FALSE( lines[5].are_whole[0] );
}

TEST_CASE(
	"measure_cross_lines should measure the four products of complex pairs, "
	"none conjugated",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	// l = (0, 1 + 2i, 0) and r = (0, 0, 3 + 4i) along the first axis:
	// component 0 is (1 + 2i)(3 + 4i) = (3 − 8) + (4 + 6)i, minus nothing.
	const auto left = make_floats(
		{ 3, 1 },
		numerical_type::complex_float32,
		{ 0.0F, 0.0F, 1.0F, 2.0F, 0.0F, 0.0F },
		context
	);
	const auto right = make_floats(
		{ 3, 1 },
		numerical_type::complex_float32,
		{ 0.0F, 0.0F, 0.0F, 0.0F, 3.0F, 4.0F },
		context
	);

	const auto lines =
		measure_cross_lines(const_array_ref(left), const_array_ref(right), 0);

	REQUIRE( lines.size() == 3 );
	CHECK( lines[0].magnitudes[0] == 3.0 + 8.0 );
	CHECK( lines[0].sums[0] == -5.0 );
	CHECK( lines[0].magnitudes[1] == 4.0 + 6.0 );
	CHECK( lines[0].sums[1] == 10.0 );
	// Component 1 is 0·0 − 0·(3 + 4i): every term is zero.
	CHECK( lines[1].magnitudes[0] == 0.0 );
	CHECK( lines[1].magnitudes[1] == 0.0 );
}

TEST_CASE(
	"measure_cross_lines should refuse an axis without three components",
	"[reduction_lines][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const auto vectors =
		make_floats({ 2, 3 }, numerical_type::float32, {}, context);
	const auto pairs =
		make_floats({ 2, 2 }, numerical_type::float32, {}, context);

	CHECK_THROWS_AS(
		measure_cross_lines(
			const_array_ref(vectors),
			const_array_ref(pairs),
			1
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		measure_cross_lines(
			const_array_ref(vectors),
			const_array_ref(vectors),
			2
		),
		std::invalid_argument
	);
}
