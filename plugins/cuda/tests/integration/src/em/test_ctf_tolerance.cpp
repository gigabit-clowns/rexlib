// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "../test_fixture.hpp"
#include "ctf_tolerance.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>
#include <rexlib/functional/creation.hpp>

#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

/// A contiguous array of parameters in host memory.
template <typename T>
array make_parameters(
	const std::vector<T> &values,
	const std::vector<std::size_t> &extents,
	numerical_type type,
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
		values.size() * sizeof(T)
	);
	return result;
}

} // anonymous namespace

TEST_CASE(
	"measure_ctf_distances should bound the phase by its terms and add the "
	"error of the sines",
	"[ctf_tolerance]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const em::ctf_optics optics(300.0, 2.7, 0.1);
	const std::vector<double> parameters = { 2.0e4, 0.5 };
	const auto distances = cuda::measure_ctf_distances(
		numerical_type::float64,
		make_parameters(
			parameters,
			{ 1, 2 },
			numerical_type::float64,
			context
		),
		1,
		8,
		optics,
		1.0
	);
	REQUIRE( distances.size() == 5 );

	const auto coefficients = em::make_ctf_phase_coefficients(optics, 1.0, 8);
	const double u = std::numeric_limits<double>::epsilon() / 2.0;
	const double gamma = 4.0 * u / (1.0 - 4.0 * u);
	const double phase = std::abs(0.5 + coefficients.get_amplitude_phase());
	for (std::size_t k = 0; k < distances.size(); ++k)
	{
		INFO( k );
		const auto s = static_cast<double>(k * k);
		const double terms =
			std::abs(coefficients.get_defocus_scale() * 2.0e4 * s) +
			std::abs(coefficients.get_aberration() * s * s) + phase;
		CHECK(
			distances[k] == Catch::Approx(
				2.0 * gamma * terms + 6.0 * u
			).epsilon(1e-12)
		);
	}
}

TEST_CASE(
	"measure_ctf_distances should add the casts of the astigmatism in two "
	"dimensions and order the rows with the negative frequencies last",
	"[ctf_tolerance]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const em::ctf_optics optics(300.0, 2.7, 0.1);
	// Equal defoci: no astigmatism, a distance even in k_y.
	const std::vector<float> round = { 1.0e4f, 1.0e4f, 0.3f, 0.0f };
	const auto even = cuda::measure_ctf_distances(
		numerical_type::float32,
		make_parameters(
			round,
			{ 4 },
			numerical_type::float32,
			context
		),
		2,
		4,
		optics,
		1.0
	);
	// Rows 0, 1, 2 and 3 have frequencies 0, 1, -2 and -1; three columns.
	REQUIRE( even.size() == 12 );
	CHECK( even[1 * 3 + 2] == even[3 * 3 + 2] );
	CHECK( even[2 * 3 + 1] > even[1 * 3 + 1] );

	// Unequal defoci add the casts of the axial and diagonal coefficients.
	const std::vector<float> astigmatic = { 1.2e4f, 0.8e4f, 0.3f, 0.0f };
	const auto skewed = cuda::measure_ctf_distances(
		numerical_type::float32,
		make_parameters(
			astigmatic,
			{ 4 },
			numerical_type::float32,
			context
		),
		2,
		4,
		optics,
		1.0
	);
	REQUIRE( skewed.size() == 12 );
	CHECK( skewed[0] == even[0] );
	CHECK( skewed[1 * 3 + 2] > even[1 * 3 + 2] );
}

TEST_CASE(
	"measure_ctf_distances should let an element whose phase may overflow "
	"be anything",
	"[ctf_tolerance]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const em::ctf_optics optics(300.0, 2.7, 0.1);
	const std::vector<float> parameters = {
		std::numeric_limits<float>::max(), 0.0f,
		std::numeric_limits<float>::quiet_NaN(), 0.0f,
	};
	const auto distances = cuda::measure_ctf_distances(
		numerical_type::float32,
		make_parameters(
			parameters,
			{ 2, 2 },
			numerical_type::float32,
			context
		),
		1,
		4,
		optics,
		0.01
	);
	REQUIRE( distances.size() == 6 );
	// Pixels of 0.01 angstroms scale the defocus past 1, so the greatest
	// float defocus overflows at k = 1. At k = 0 only the phase shift
	// remains.
	CHECK( std::isfinite(distances[0]) );
	CHECK( std::isinf(distances[1]) );
	CHECK( std::isinf(distances[3]) );
}

TEST_CASE(
	"measure_ctf_distances should refuse what is no CTF's parameters",
	"[ctf_tolerance]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const em::ctf_optics optics(300.0, 2.7, 0.1);
	const std::vector<double> parameters(4, 0.0);
	const auto view =
		make_parameters(
			parameters,
			{ 4 },
			numerical_type::float64,
			context
		);
	CHECK_THROWS_AS(
		cuda::measure_ctf_distances(
			numerical_type::int32, view, 2, 4, optics, 1.0
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		cuda::measure_ctf_distances(
			numerical_type::float64, view, 3, 4, optics, 1.0
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		cuda::measure_ctf_distances(
			numerical_type::float64, view, 1, 4, optics, 1.0
		),
		std::invalid_argument
	);
}
