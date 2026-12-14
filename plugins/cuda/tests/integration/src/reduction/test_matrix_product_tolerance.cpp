// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../test_fixture.hpp"
#include "matrix_product_tolerance.hpp"
#include "vecdot_tolerance.hpp"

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
#include <cstddef>
#include <cstring>
#include <vector>

using namespace rexlib;
using rexlib::cuda::make_matrix_product_tolerance;
using rexlib::cuda::matrix_product_form;
using rexlib::cuda::measure_matrix_product_lines;
using rexlib::cuda::measure_vecdot_distance;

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

} // anonymous namespace

TEST_CASE(
	"make_matrix_product_tolerance should be exact for types that wrap",
	"[matrix_product_tolerance][cpu]"
)
{
	CHECK(
		make_matrix_product_tolerance(
			numerical_type::int32,
			matrix_product_form::matrix_matrix
		).is_exact()
	);
	CHECK(
		make_matrix_product_tolerance(
			numerical_type::uint64,
			matrix_product_form::vector_matrix
		).is_exact()
	);
	CHECK(
		make_matrix_product_tolerance(
			numerical_type::boolean,
			matrix_product_form::matrix_vector
		).is_exact()
	);
}

TEST_CASE(
	"make_matrix_product_tolerance should allow each element the distance "
	"of its vecdot line, with the special values unspecified",
	"[matrix_product_tolerance][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const auto left = make_floats(
		{ 2, 3 },
		{ 0.1F, 0.2F, 0.3F, 1.0F, 0.0F, 0.0F },
		context
	);
	const auto right = make_floats({ 3 }, { 0.7F, 0.5F, 0.3F }, context);
	const std::array<const_array_ref, 2> inputs = {
		const_array_ref(left),
		const_array_ref(right)
	};

	const auto tolerance = make_matrix_product_tolerance(
		numerical_type::float32,
		matrix_product_form::matrix_vector
	);
	const auto lines = measure_matrix_product_lines(
		inputs[0],
		inputs[1],
		matrix_product_form::matrix_vector
	);

	REQUIRE( tolerance.is_within_distances() );
	CHECK( tolerance.has_unspecified_special_values() );
	const auto distances = tolerance.measure_distances(make_span(inputs));
	REQUIRE( distances.size() == 2 );
	REQUIRE( lines.size() == 2 );
	CHECK(
		distances[0]
			== measure_vecdot_distance(numerical_type::float32, lines[0])
	);
	CHECK( distances[0] > 0.0 );
	CHECK(
		distances[1]
			== measure_vecdot_distance(numerical_type::float32, lines[1])
	);
}
