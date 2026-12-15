// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "../test_fixture.hpp"
#include "spectrum_tolerance.hpp"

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
#include <complex>
#include <cstddef>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

/// A contiguous array in host memory.
template <typename T>
array make_host_array(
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
	if (!values.empty())
	{
		std::memcpy(
			get_host_data(array_ref(result)),
			values.data(),
			values.size() * sizeof(T)
		);
	}
	return result;
}

/// The distance of an element of modulus m (|X_re| + |X_im|) of a type of
/// unit roundoff u, as the analysis gives it.
template <typename T>
double expected_distance(double modulus)
{
	const double pi = 3.14159265358979323846;
	const double u = std::numeric_limits<T>::epsilon() / 2.0;
	const double u_double = std::numeric_limits<double>::epsilon() / 2.0;
	const double gamma = 2.0 * u / (1.0 - 2.0 * u);
	const double scale = (
		8.0 * pi * u + 4.0 * u +
		3.0 * (u + (8.0 * pi + 4.0) * u_double) + gamma +
		2.0 * gamma
	) * (1.0 + 8.0 * u);
	return modulus * scale +
		4.0 * static_cast<double>(std::numeric_limits<T>::denorm_min());
}

} // anonymous namespace

TEST_CASE(
	"measure_translation_distances should bound each element by its modulus",
	"[spectrum_tolerance]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	// One image of 2 by 2 pixels: rows of 2 columns.
	const std::vector<std::complex<float>> spectrum = {
		{ 1.0f, -2.0f }, { 0.0f, 0.0f }, { -0.5f, 0.25f }, { 3.0f, 4.0f },
	};
	const std::vector<float> shift = { 0.3f, -1.7f };
	const auto distances = cuda::measure_translation_distances(
		make_host_array(
			spectrum,
			{ 2, 2 },
			numerical_type::complex_float32,
			context
		),
		make_host_array(shift, { 2 }, numerical_type::float32, context)
	);
	REQUIRE( distances.size() == 4 );
	CHECK( distances[0] == Catch::Approx(expected_distance<float>(3.0)) );
	CHECK( distances[1] == expected_distance<float>(0.0) );
	CHECK( distances[2] == Catch::Approx(expected_distance<float>(0.75)) );
	CHECK( distances[3] == Catch::Approx(expected_distance<float>(7.0)) );
}

TEST_CASE(
	"measure_translation_distances should broadcast the shifts and the "
	"spectra over each other",
	"[spectrum_tolerance]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	// Two spectra of an image of 1 pixel against three shifts: the batch
	// (2, 1) of the spectra and (3) of the shifts broadcast to (2, 3).
	const std::vector<std::complex<double>> spectra = {
		{ 1.0, 0.0 }, { 0.0, 4.0 },
	};
	const std::vector<double> shifts = { 0.0, 0.0, 1.0, 1.0, 2.0, 2.0 };
	const auto distances = cuda::measure_translation_distances(
		make_host_array(
			spectra,
			{ 2, 1, 1, 1 },
			numerical_type::complex_float64,
			context
		),
		make_host_array(shifts, { 3, 2 }, numerical_type::float64, context)
	);
	REQUIRE( distances.size() == 6 );
	for (std::size_t shift = 0; shift < 3; ++shift)
	{
		INFO( shift );
		CHECK(
			distances[shift] ==
			Catch::Approx(expected_distance<double>(1.0))
		);
		CHECK(
			distances[3 + shift] ==
			Catch::Approx(expected_distance<double>(4.0))
		);
	}
}

TEST_CASE(
	"measure_translation_distances should give no distance for an empty "
	"batch the shifts broadcast along",
	"[spectrum_tolerance]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const auto distances = cuda::measure_translation_distances(
		make_host_array(
			std::vector<std::complex<float>>{},
			{ 0, 4, 3 },
			numerical_type::complex_float32,
			context
		),
		make_host_array(
			std::vector<float>{ 0.5f, 0.5f },
			{ 2 },
			numerical_type::float32,
			context
		)
	);
	CHECK( distances.empty() );
}

TEST_CASE(
	"measure_translation_distances should leave elements that are not "
	"finite, or may overflow, unbounded",
	"[spectrum_tolerance]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const float maximum = std::numeric_limits<float>::max();
	const float nan = std::numeric_limits<float>::quiet_NaN();
	const std::vector<std::complex<float>> spectrum = {
		{ nan, 0.0f }, { maximum, maximum },
	};
	const auto infinity = std::numeric_limits<double>::infinity();

	const auto distances = cuda::measure_translation_distances(
		make_host_array(
			spectrum,
			{ 2, 1, 1 },
			numerical_type::complex_float32,
			context
		),
		make_host_array(
			std::vector<float>{ 0.5f, 0.5f },
			{ 2 },
			numerical_type::float32,
			context
		)
	);
	REQUIRE( distances.size() == 2 );
	CHECK( distances[0] == infinity );
	CHECK( distances[1] == infinity );

	const std::vector<std::complex<float>> finite = {
		{ 1.0f, 0.0f }, { 1.0f, 0.0f },
	};
	const auto unshifted = cuda::measure_translation_distances(
		make_host_array(
			finite,
			{ 2, 1, 1 },
			numerical_type::complex_float32,
			context
		),
		make_host_array(
			std::vector<float>{ nan, 0.5f },
			{ 2 },
			numerical_type::float32,
			context
		)
	);
	REQUIRE( unshifted.size() == 2 );
	CHECK( unshifted[0] == infinity );
	CHECK( unshifted[1] == infinity );
}

TEST_CASE(
	"measure_translation_distances should reject types and extents of "
	"another operation",
	"[spectrum_tolerance]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const std::vector<std::complex<float>> spectrum(4);
	const auto spectra = make_host_array(
		spectrum,
		{ 2, 2 },
		numerical_type::complex_float32,
		context
	);
	const std::vector<double> wide = { 0.0, 0.0 };

	CHECK_THROWS_AS(
		cuda::measure_translation_distances(
			spectra,
			make_host_array(wide, { 2 }, numerical_type::float64, context)
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		cuda::measure_translation_distances(
			make_host_array(
				spectrum,
				{ 4 },
				numerical_type::complex_float32,
				context
			),
			make_host_array(
				std::vector<float>{ 0.0f, 0.0f },
				{ 2 },
				numerical_type::float32,
				context
			)
		),
		std::invalid_argument
	);
}
