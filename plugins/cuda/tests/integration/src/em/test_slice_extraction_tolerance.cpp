// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "../test_fixture.hpp"
#include "slice_extraction_tolerance.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/parameters/weight_precision.hpp>
#include <rexlib/functional/creation.hpp>

#include <complex>
#include <cstddef>
#include <limits>
#include <vector>

using namespace rexlib;

namespace
{

/// A contiguous array in host memory, every element a value.
template <typename T>
array make_filled(
	const std::vector<std::size_t> &extents,
	numerical_type type,
	T value,
	const execution_context &context
)
{
	auto result = empty(
		make_contiguous_array_descriptor(make_span(extents), type),
		memory_resource_affinity::host,
		context
	);
	auto *data = static_cast<T*>(get_host_data(array_ref(result)));
	std::size_t count = 1;
	for (const auto extent : extents)
	{
		count *= extent;
	}
	for (std::size_t i = 0; i < count; ++i)
	{
		data[i] = value;
	}
	return result;
}

/// The 3x4 identity transforms of a batch, [I | 0].
template <typename T>
array make_identities(
	const std::vector<std::size_t> &batch,
	numerical_type type,
	const execution_context &context
)
{
	auto extents = batch;
	extents.push_back(3);
	extents.push_back(4);
	auto result = make_filled<T>(extents, type, T(0), context);
	auto *data = static_cast<T*>(get_host_data(array_ref(result)));
	std::size_t count = 1;
	for (const auto extent : batch)
	{
		count *= extent;
	}
	for (std::size_t i = 0; i < count; ++i)
	{
		for (std::size_t row = 0; row < 3; ++row)
		{
			data[12 * i + 5 * row] = T(1);
		}
	}
	return result;
}

/// Radial weights 2, 0 and 1 for the shells of a slice of 4.
template <typename T>
array make_radial(numerical_type type, const execution_context &context)
{
	auto result = make_filled<T>({ 3 }, type, T(0), context);
	auto *data = static_cast<T*>(get_host_data(array_ref(result)));
	data[0] = T(2);
	data[2] = T(1);
	return result;
}

/// The element of (k_x, k_y) in a slice of 4, row-major.
std::size_t element_of(int k_x, int k_y)
{
	const auto row = k_y < 0 ? k_y + 4 : k_y;
	return static_cast<std::size_t>(3 * row + k_x);
}

} // anonymous namespace

TEST_CASE(
	"measure_slice_extraction_distances should bound an element by its "
	"terms and its radial weight, and give 0 where both sides write 0",
	"[slice_extraction_tolerance]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const auto complex64 = numerical_type::complex_float32;
	const auto float32 = numerical_type::float32;

	// The identity reads one voxel, of modulus 1, at each frequency.
	const auto distances = cuda::measure_slice_extraction_distances(
		make_filled<std::complex<float>>(
			{ 4, 4, 3 },
			complex64,
			std::complex<float>(1.0F, 0.0F),
			context
		),
		make_identities<float>({}, float32, context),
		make_radial<float>(float32, context),
		4,
		em::gridding_window::nearest()
	);
	REQUIRE( distances.size() == 12 );

	const double epsilon = std::numeric_limits<float>::epsilon();
	// One tap and the device's translation factor: (1 + 8 + 5) eps |r| |V|,
	// r = 2 on the shell 0.
	CHECK( distances[element_of(0, 0)] == Catch::Approx(28.0 * epsilon) );
	// The shell 1 weighs 0.
	CHECK( distances[element_of(1, 0)] == 0.0 );
	CHECK( distances[element_of(0, 1)] == 0.0 );
	CHECK( distances[element_of(1, -1)] == 0.0 );
	// x or y at n / 2 is not extracted.
	CHECK( distances[element_of(2, 0)] == 0.0 );
	CHECK( distances[element_of(0, -2)] == 0.0 );
}

TEST_CASE(
	"measure_slice_extraction_distances should add the coarse weights' "
	"2^-6 sum |V| for the linear window in complex64 only",
	"[slice_extraction_tolerance]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const auto float32 = numerical_type::float32;
	const auto float64 = numerical_type::float64;
	const auto ones64 = make_filled<std::complex<float>>(
		{ 4, 4, 3 },
		numerical_type::complex_float32,
		std::complex<float>(1.0F, 0.0F),
		context
	);
	const auto ones128 = make_filled<std::complex<double>>(
		{ 4, 4, 3 },
		numerical_type::complex_float64,
		std::complex<double>(1.0, 0.0),
		context
	);
	const auto identity32 = make_identities<float>({}, float32, context);
	const auto identity64 = make_identities<double>({}, float64, context);
	const auto radial32 = make_radial<float>(float32, context);
	const auto radial64 = make_radial<double>(float64, context);
	const auto linear = em::gridding_window::linear();
	const auto kaiser_bessel = em::gridding_window::kaiser_bessel(2.0, 9.0);
	const auto coarse = em::weight_precision::coarse;

	SECTION( "the linear window in complex64" )
	{
		const auto exact = cuda::measure_slice_extraction_distances(
			ones64,
			identity32,
			radial32,
			4,
			linear
		);
		const auto relaxed = cuda::measure_slice_extraction_distances(
			ones64,
			identity32,
			radial32,
			4,
			linear,
			coarse
		);
		REQUIRE( relaxed.size() == exact.size() );

		// The 8 voxels from the origin to (1, 1, 1), all present, |r| = 2.
		const auto origin = element_of(0, 0);
		CHECK(
			relaxed[origin] - exact[origin] ==
			Catch::Approx(2.0 * 8.0 / 64.0)
		);
		// Nothing where both sides write 0.
		CHECK( relaxed[element_of(1, 0)] == 0.0 );
		CHECK( relaxed[element_of(2, 0)] == 0.0 );
	}

	SECTION( "complex128, which the device weighs exactly" )
	{
		CHECK(
			cuda::measure_slice_extraction_distances(
				ones128,
				identity64,
				radial64,
				4,
				linear,
				coarse
			) ==
			cuda::measure_slice_extraction_distances(
				ones128,
				identity64,
				radial64,
				4,
				linear
			)
		);
	}

	SECTION( "every other window" )
	{
		CHECK(
			cuda::measure_slice_extraction_distances(
				ones64,
				identity32,
				radial32,
				4,
				kaiser_bessel,
				coarse
			) ==
			cuda::measure_slice_extraction_distances(
				ones64,
				identity32,
				radial32,
				4,
				kaiser_bessel
			)
		);
	}
}

TEST_CASE(
	"measure_slice_extraction_distances should give the distances of the "
	"broadcast batch",
	"[slice_extraction_tolerance]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const auto float32 = numerical_type::float32;
	const auto volumes = make_filled<std::complex<float>>(
		{ 2, 1, 4, 4, 3 },
		numerical_type::complex_float32,
		std::complex<float>(1.0F, 0.0F),
		context
	);

	SECTION( "volumes of (2, 1) and transforms of (3)" )
	{
		const auto distances = cuda::measure_slice_extraction_distances(
			volumes,
			make_identities<float>({ 3 }, float32, context),
			make_radial<float>(float32, context),
			4,
			em::gridding_window::nearest()
		);

		REQUIRE( distances.size() == 6 * 12 );
		for (std::size_t slice = 0; slice < 6; ++slice)
		{
			INFO( slice );
			CHECK( distances[12 * slice] == distances[0] );
		}
	}

	SECTION( "transforms of (0)" )
	{
		CHECK(
			cuda::measure_slice_extraction_distances(
				volumes,
				make_identities<float>({ 0 }, float32, context),
				make_radial<float>(float32, context),
				4,
				em::gridding_window::nearest()
			).empty()
		);
	}
}
