// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../test_fixture.hpp"
#include "fourier_tolerance.hpp"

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
#include <cstring>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using cuda::fourier_level_error;
using cuda::fourier_real_levels;
using cuda::make_fourier_tolerance;
using cuda::make_real_fourier_tolerance;
using cuda::measure_fourier_distance;
using cuda::measure_real_fourier_distance;

namespace
{

/// A contiguous float array in host memory of a context.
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
	std::memcpy(
		get_host_data(array_ref(result)),
		values.data(),
		values.size() * sizeof(float)
	);
	return result;
}

} // anonymous namespace

TEST_CASE(
	"measure_fourier_distance should allow both sides the error of every "
	"level, relative to the norm of the output",
	"[fourier_tolerance][cpu]"
)
{
	const std::vector<std::size_t> extents = { 8, 5 };
	const auto unit = std::ldexp(1.0, -24);
	// Levels: 3 + 2 for 8 points, 3 + 2 for 5; the output's norm is
	// √40·‖x‖₂, scaled by a half.
	const auto expected = 2.0 * (fourier_level_error * 10.0 + 1.0) * unit *
		std::sqrt(40.0 * 9.0) * 0.5;

	const auto distance = measure_fourier_distance(
		numerical_type::complex_float32,
		make_span(extents),
		9.0,
		0.5
	);

	CHECK( distance >= expected );
	CHECK( distance <= expected * 1.000001 );
}

TEST_CASE(
	"measure_fourier_distance should let a line of zeros agree whatever the "
	"sign of its zeros, and refuse a real type",
	"[fourier_tolerance][cpu]"
)
{
	const std::vector<std::size_t> extents = { 1 };

	const auto single = measure_fourier_distance(
		numerical_type::complex_float32,
		make_span(extents),
		0.0,
		1.0
	);
	const auto twice = measure_fourier_distance(
		numerical_type::complex_float64,
		make_span(extents),
		0.0,
		1.0
	);

	CHECK( single == static_cast<double>(
		std::numeric_limits<float>::denorm_min()
	) );
	CHECK( twice == std::numeric_limits<double>::denorm_min() );
	CHECK_THROWS_AS(
		measure_fourier_distance(
			numerical_type::float32,
			make_span(extents),
			1.0,
			1.0
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"make_fourier_tolerance should give each element the distance of the "
	"line it is a transform of, in row-major order",
	"[fourier_tolerance][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	// Rows of norms 1 and 5 along axis 1, transformed with the forward
	// normalization, which divides by 3 points.
	const auto input = make_floats(
		{ 2, 3 },
		numerical_type::float32,
		{ 1.0F, 0.0F, 0.0F, 3.0F, 0.0F, -4.0F },
		fixture.get_cpu_context()
	);
	const std::vector<const_array_ref> inputs = { const_array_ref(input) };
	const std::vector<std::size_t> extents = { 3 };

	const auto tolerance = make_fourier_tolerance(
		numerical_type::complex_float32,
		{ 1 },
		ops::fourier_normalization::forward,
		ops::fourier_direction::forward
	);
	const auto distances = tolerance.measure_distances(make_span(inputs));

	const auto first = measure_fourier_distance(
		numerical_type::complex_float32,
		make_span(extents),
		1.0,
		1.0 / 3.0
	);
	const auto second = measure_fourier_distance(
		numerical_type::complex_float32,
		make_span(extents),
		25.0,
		1.0 / 3.0
	);
	REQUIRE( distances.size() == 6 );
	CHECK( distances[0] == first );
	CHECK( distances[2] == first );
	CHECK( distances[3] == second );
	CHECK( distances[5] == second );
	CHECK( tolerance.is_within_distances() );
}

TEST_CASE(
	"measure_real_fourier_distance should allow one more level than a "
	"complex transform",
	"[fourier_tolerance][cpu]"
)
{
	const std::vector<std::size_t> extents = { 8, 5 };
	const auto unit = std::ldexp(1.0, -24);
	const auto expected = 2.0 *
		(fourier_level_error * (10.0 + fourier_real_levels) + 1.0) * unit *
		std::sqrt(40.0 * 9.0) * 0.5;

	const auto distance = measure_real_fourier_distance(
		numerical_type::complex_float32,
		make_span(extents),
		9.0,
		0.5
	);

	CHECK( distance >= expected );
	CHECK( distance <= expected * 1.000001 );
}

TEST_CASE(
	"make_real_fourier_tolerance should measure a signal's lines over its "
	"half spectrum, and a half spectrum's lines doubled over its signal",
	"[fourier_tolerance][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();

	SECTION( "forward" )
	{
		// Rows of norms 1 and 5 along axis 1, of 3 samples and 2
		// coefficients.
		const auto input = make_floats(
			{ 2, 3 },
			numerical_type::float32,
			{ 1.0F, 0.0F, 0.0F, 3.0F, 0.0F, -4.0F },
			context
		);
		const std::vector<const_array_ref> inputs = { const_array_ref(input) };
		const std::vector<std::size_t> extents = { 3 };

		const auto distances = make_real_fourier_tolerance(
			numerical_type::complex_float32,
			{ 1 },
			3,
			ops::fourier_normalization::backward,
			ops::fourier_direction::forward
		).measure_distances(make_span(inputs));

		REQUIRE( distances.size() == 4 );
		CHECK(
			distances[1] == measure_real_fourier_distance(
				numerical_type::complex_float32,
				make_span(extents),
				1.0,
				1.0
			)
		);
		CHECK(
			distances[2] == measure_real_fourier_distance(
				numerical_type::complex_float32,
				make_span(extents),
				25.0,
				1.0
			)
		);
	}

	SECTION( "inverse" )
	{
		// One row of 2 coefficients of norm 5, restored to 3 samples.
		const auto input = make_floats(
			{ 1, 2 },
			numerical_type::complex_float32,
			{ 3.0F, 0.0F, 0.0F, -4.0F },
			context
		);
		const std::vector<const_array_ref> inputs = { const_array_ref(input) };
		const std::vector<std::size_t> extents = { 3 };

		const auto distances = make_real_fourier_tolerance(
			numerical_type::complex_float32,
			{ 1 },
			3,
			ops::fourier_normalization::backward,
			ops::fourier_direction::inverse
		).measure_distances(make_span(inputs));

		REQUIRE( distances.size() == 3 );
		CHECK(
			distances[2] == measure_real_fourier_distance(
				numerical_type::complex_float32,
				make_span(extents),
				50.0,
				1.0 / 3.0
			)
		);
	}

	CHECK_THROWS_AS(
		make_real_fourier_tolerance(
			numerical_type::float32,
			{ 0 },
			3,
			ops::fourier_normalization::backward,
			ops::fourier_direction::forward
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		make_real_fourier_tolerance(
			numerical_type::complex_float32,
			{},
			3,
			ops::fourier_normalization::backward,
			ops::fourier_direction::forward
		),
		std::invalid_argument
	);
}
