// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../test_fixture.hpp"
#include "cross_tolerance.hpp"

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
#include <cstring>
#include <vector>

using namespace rexlib;
using rexlib::cuda::make_cross_tolerance;

namespace
{

/// A contiguous array of floats in host memory.
array make_floats(
	const std::vector<std::size_t> &extents,
	const std::vector<float> &values,
	const execution_context &context
)
{
	auto result = empty(
		make_contiguous_array_descriptor(
			make_span(extents),
			numerical_type::float32
		),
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

/// Twice γ(k) of single precision times a magnitude.
double twice_single_gamma(std::size_t k, double magnitude)
{
	const auto rounding = static_cast<double>(k) * std::ldexp(1.0, -24);
	return 2.0 * rounding / (1.0 - rounding) * magnitude;
}

} // anonymous namespace

TEST_CASE(
	"make_cross_tolerance should be exact for integers and a distance for "
	"inexact types",
	"[cross_tolerance][cpu]"
)
{
	CHECK( make_cross_tolerance(numerical_type::int8, 0).is_exact() );
	CHECK( make_cross_tolerance(numerical_type::uint64, 1).is_exact() );
	CHECK(
		make_cross_tolerance(numerical_type::float32, 0)
			.is_within_distances()
	);
	CHECK(
		make_cross_tolerance(numerical_type::complex_float16, 1)
			.is_within_distances()
	);
}

TEST_CASE(
	"make_cross_tolerance should bound each component by the line of its "
	"two pairs",
	"[cross_tolerance][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	// l = (0.1, 2, 3) and r = (4, 5, 6): component 0 is 2·6 − 3·5, of whole
	// terms, and component 1 is 3·4 − 0.1·6, of a term that is not.
	const auto left = make_floats({ 3 }, { 0.1F, 2.0F, 3.0F }, context);
	const auto right = make_floats({ 3 }, { 4.0F, 5.0F, 6.0F }, context);
	const std::array<const_array_ref, 2> inputs = {{
		const_array_ref(left),
		const_array_ref(right),
	}};

	const auto distances = make_cross_tolerance(numerical_type::float32, 0)
		.measure_distances(make_span(inputs));

	REQUIRE( distances.size() == 3 );
	CHECK( distances[0] == 0.0 );
	// Two roundings a term, on each side, of 12 + 0.1·6.
	const auto magnitude = 12.0 + 6.0 * static_cast<double>(0.1F);
	CHECK( distances[1] >= twice_single_gamma(2, magnitude) );
	CHECK( distances[1] <= twice_single_gamma(2, magnitude) * 1.000001 );
}
