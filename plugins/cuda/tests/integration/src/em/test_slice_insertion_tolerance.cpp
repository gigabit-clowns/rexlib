// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../test_fixture.hpp"
#include "ctf_tolerance.hpp"
#include "slice_insertion_tolerance.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/backends/portable/em/parameters/ctf_optics/contrast_transfer_function_2d.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/span.hpp>
#include <rexlib/em/functional/reconstruction.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp> // editorconfig-checker-disable-line
#include <rexlib/functional/creation.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <random>
#include <vector>

using namespace rexlib;

namespace
{

/// A contiguous array of floats in host memory.
array make_floats(
	const std::vector<std::size_t> &extents,
	numerical_type type,
	float value,
	const execution_context &context
)
{
	auto result = empty(
		make_contiguous_array_descriptor(make_span(extents), type),
		memory_resource_affinity::host,
		context
	);
	auto *data = static_cast<float*>(get_host_data(array_ref(result)));
	std::size_t count = type == numerical_type::complex_float32 ? 2 : 1;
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

float* get_floats(array &values)
{
	return static_cast<float*>(get_host_data(array_ref(values)));
}

} // anonymous namespace

TEST_CASE(
	"measure_slice_insertion_distances should see the terms the CPU adds",
	"[cuda][em][reconstruction]"
)
{
	// A NaN in one sample spreads to exactly the elements that add a term
	// of it, whatever its weight: those must be the elements whose distance
	// the bound makes NaN, for each sample of a slice in turn.
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const std::vector<em::gridding_window> windows = {
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(2.0, 9.0),
	};
	std::mt19937 generator(3);
	std::uniform_real_distribution<float> draw(-1.5F, 1.5F);
	for (const std::size_t n : { 7, 8 })
	{
		for (const std::size_t N : { 9, 16 })
		{
			const auto h = n / 2 + 1;
			const std::vector<std::size_t> volume = { N, N, N / 2 + 1 };
			const auto numerator = make_floats(
				volume,
				numerical_type::complex_float32,
				0.0F,
				context
			);
			const auto denominator =
				make_floats(volume, numerical_type::float32, 0.0F, context);
			auto transform =
				make_floats({ 3, 4 }, numerical_type::float32, 0.0F, context);
			for (std::size_t i = 0; i < 12; ++i)
			{
				get_floats(transform)[i] = draw(generator);
			}
			const auto shift =
				make_floats({ 2 }, numerical_type::float32, 0.0F, context);
			const auto weight =
				make_floats({}, numerical_type::float32, 1.0F, context);
			const auto radial =
				make_floats({ h }, numerical_type::float32, 1.0F, context);

			for (const auto &window : windows)
			{
				for (std::size_t sample = 0; sample < n * h; ++sample)
				{
					auto slice = make_floats(
						{ n, h },
						numerical_type::complex_float32,
						0.5F,
						context
					);
					get_floats(slice)[2 * sample] =
						std::numeric_limits<float>::quiet_NaN();
					const auto result = em::insert_slices(
						numerator, denominator, slice, transform, shift,
						weight, radial, window, context
					);
					const std::vector<const_array_ref> inputs = {
						numerator, denominator, slice, transform, shift,
						weight, radial
					};
					const auto distances =
						cuda::measure_slice_insertion_distances(
							make_span(inputs), window, 0
						);
					const auto *values = static_cast<const float*>(
						get_host_data(const_array_ref(result.first))
					);
					std::size_t disagreements = 0;
					for (std::size_t i = 0; i < distances.size(); ++i)
					{
						const auto is_nan = std::isnan(values[2 * i]) ||
							std::isnan(values[2 * i + 1]);
						disagreements +=
							is_nan != std::isnan(distances[i]) ? 1 : 0;
					}
					INFO(
						"n = " << n << ", N = " << N << ", sample " << sample
					);
					CHECK( disagreements == 0 );
				}
			}
		}
	}
}

TEST_CASE(
	"measure_slice_insertion_distances should bound each element by its "
	"terms",
	"[cuda][em][reconstruction]"
)
{
	// The identity places the sample k on the voxel (k_x, k_y, 0) with the
	// box window, a term of weight 1; the accumulators hold 2.
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const std::size_t n = 4;
	const std::size_t N = 4;
	const std::vector<std::size_t> volume = { N, N, N / 2 + 1 };
	const auto numerator = make_floats(
		volume,
		numerical_type::complex_float32,
		2.0F,
		context
	);
	const auto denominator =
		make_floats(volume, numerical_type::float32, 2.0F, context);
	const auto slice = make_floats(
		{ n, n / 2 + 1 },
		numerical_type::complex_float32,
		3.0F,
		context
	);
	auto transform =
		make_floats({ 3, 4 }, numerical_type::float32, 0.0F, context);
	get_floats(transform)[0] = 1.0F;
	get_floats(transform)[5] = 1.0F;
	get_floats(transform)[10] = 1.0F;
	const auto shift =
		make_floats({ 2 }, numerical_type::float32, 0.0F, context);
	const auto weight = make_floats({}, numerical_type::float32, 0.5F, context);
	const auto radial =
		make_floats({ n / 2 + 1 }, numerical_type::float32, 1.0F, context);
	const std::vector<const_array_ref> inputs = {
		numerator, denominator, slice, transform, shift, weight, radial
	};

	const auto numerators = cuda::measure_slice_insertion_distances(
		make_span(inputs), em::gridding_window::nearest(), 0
	);
	const auto denominators = cuda::measure_slice_insertion_distances(
		make_span(inputs), em::gridding_window::nearest(), 1
	);
	const auto epsilon =
		static_cast<double>(std::numeric_limits<float>::epsilon());
	// The voxel (0, 1, 0) at z = 0: the sample k = (0, 1), one term of
	// weight 0.5 and parts 3 and 3. The voxel at z = 1 has none.
	const std::size_t inserted = 1 * (N / 2 + 1);
	const std::size_t empty = N * (N / 2 + 1) + inserted;
	CHECK( numerators[inserted] == (2.0 + 64.0) * epsilon * (4.0 + 3.0) );
	CHECK( denominators[inserted] == (2.0 + 64.0) * epsilon * (2.0 + 0.5) );
	CHECK( numerators[empty] == 64.0 * epsilon * 4.0 );
	CHECK( denominators[empty] == 64.0 * epsilon * 2.0 );
}

TEST_CASE(
	"measure_slice_insertion_distances should be infinite where a side may "
	"overflow",
	"[cuda][em][reconstruction]"
)
{
	// The identity places the sample k on the voxel (k_x, k_y, 0) with the
	// box window. Samples of a quarter of the greatest float may overflow
	// in the products either side forms, so the voxels they reach are not
	// bounded, and the others are.
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const std::size_t n = 4;
	const std::size_t N = 4;
	const std::vector<std::size_t> volume = { N, N, N / 2 + 1 };
	const auto numerator = make_floats(
		volume,
		numerical_type::complex_float32,
		2.0F,
		context
	);
	const auto denominator =
		make_floats(volume, numerical_type::float32, 2.0F, context);
	const auto slice = make_floats(
		{ n, n / 2 + 1 },
		numerical_type::complex_float32,
		std::numeric_limits<float>::max() / 4.0F,
		context
	);
	auto transform =
		make_floats({ 3, 4 }, numerical_type::float32, 0.0F, context);
	get_floats(transform)[0] = 1.0F;
	get_floats(transform)[5] = 1.0F;
	get_floats(transform)[10] = 1.0F;
	const auto shift =
		make_floats({ 2 }, numerical_type::float32, 0.0F, context);
	const auto weight = make_floats({}, numerical_type::float32, 0.5F, context);
	const auto radial =
		make_floats({ n / 2 + 1 }, numerical_type::float32, 1.0F, context);
	const std::vector<const_array_ref> inputs = {
		numerator, denominator, slice, transform, shift, weight, radial
	};

	const auto numerators = cuda::measure_slice_insertion_distances(
		make_span(inputs), em::gridding_window::nearest(), 0
	);
	const auto denominators = cuda::measure_slice_insertion_distances(
		make_span(inputs), em::gridding_window::nearest(), 1
	);
	const std::size_t inserted = 1 * (N / 2 + 1);
	const std::size_t empty = N * (N / 2 + 1) + inserted;
	CHECK( std::isinf(numerators[inserted]) );
	CHECK( std::isfinite(denominators[inserted]) );
	CHECK( std::isfinite(numerators[empty]) );
}

TEST_CASE(
	"measure_slice_insertion_distances should see the terms the CPU adds "
	"through the weights of the frequencies",
	"[cuda][em][reconstruction]"
)
{
	// A NaN in one weight of the frequencies spreads to exactly the
	// elements of the denominator that add a term of its sample: those
	// must be the elements whose distance the bound makes NaN, and the
	// numerator takes none.
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const std::vector<em::gridding_window> windows = {
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(2.0, 9.0),
	};
	const auto weighting = cuda::slice_insertion_weighting::spectrum();
	std::mt19937 generator(5);
	std::uniform_real_distribution<float> draw(-1.5F, 1.5F);
	for (const std::size_t n : { 7, 8 })
	{
		for (const std::size_t N : { 9, 16 })
		{
			const auto h = n / 2 + 1;
			const std::vector<std::size_t> volume = { N, N, N / 2 + 1 };
			const auto numerator = make_floats(
				volume,
				numerical_type::complex_float32,
				0.0F,
				context
			);
			const auto denominator =
				make_floats(volume, numerical_type::float32, 0.0F, context);
			const auto slice = make_floats(
				{ n, h },
				numerical_type::complex_float32,
				0.5F,
				context
			);
			auto transform =
				make_floats({ 3, 4 }, numerical_type::float32, 0.0F, context);
			for (std::size_t i = 0; i < 12; ++i)
			{
				get_floats(transform)[i] = draw(generator);
			}
			const auto shift =
				make_floats({ 2 }, numerical_type::float32, 0.0F, context);
			const auto weight =
				make_floats({}, numerical_type::float32, 1.0F, context);
			const auto radial =
				make_floats({ h }, numerical_type::float32, 1.0F, context);

			for (const auto &window : windows)
			{
				for (std::size_t sample = 0; sample < n * h; ++sample)
				{
					auto spectrum = make_floats(
						{ n, h },
						numerical_type::float32,
						0.75F,
						context
					);
					get_floats(spectrum)[sample] =
						std::numeric_limits<float>::quiet_NaN();
					const auto result = em::insert_weighted_slices(
						numerator, denominator, slice, spectrum, transform,
						shift, weight, radial, window, context
					);
					const std::vector<const_array_ref> inputs = {
						numerator, denominator, slice, spectrum, transform,
						shift, weight, radial
					};
					const auto numerators =
						cuda::measure_slice_insertion_distances(
							make_span(inputs), window, 0, weighting
						);
					const auto denominators =
						cuda::measure_slice_insertion_distances(
							make_span(inputs), window, 1, weighting
						);
					const auto *numerator_values = static_cast<const float*>(
						get_host_data(const_array_ref(result.first))
					);
					const auto *denominator_values =
						static_cast<const float*>(
							get_host_data(const_array_ref(result.second))
						);
					std::size_t disagreements = 0;
					std::size_t numerator_nans = 0;
					for (std::size_t i = 0; i < denominators.size(); ++i)
					{
						disagreements +=
							std::isnan(denominator_values[i]) !=
							std::isnan(denominators[i]) ? 1 : 0;
						numerator_nans +=
							std::isnan(numerator_values[2 * i]) ||
							std::isnan(numerators[i]) ? 1 : 0;
					}
					INFO(
						"n = " << n << ", N = " << N << ", sample " << sample
					);
					CHECK( disagreements == 0 );
					CHECK( numerator_nans == 0 );
				}
			}
		}
	}
}

TEST_CASE(
	"measure_slice_insertion_distances should bound each element by the "
	"weighted terms of the siblings of insert_slices",
	"[cuda][em][reconstruction]"
)
{
	// As the unweighted case: the identity places the sample k on the voxel
	// (k_x, k_y, 0) with the box window, one term of weight 0.5 and parts 3
	// and 3 at the voxel (0, 1, 0); the accumulators hold 2.
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const std::size_t n = 4;
	const std::size_t N = 4;
	const std::vector<std::size_t> volume = { N, N, N / 2 + 1 };
	const auto numerator = make_floats(
		volume,
		numerical_type::complex_float32,
		2.0F,
		context
	);
	const auto denominator =
		make_floats(volume, numerical_type::float32, 2.0F, context);
	const auto slice = make_floats(
		{ n, n / 2 + 1 },
		numerical_type::complex_float32,
		3.0F,
		context
	);
	auto transform =
		make_floats({ 3, 4 }, numerical_type::float32, 0.0F, context);
	get_floats(transform)[0] = 1.0F;
	get_floats(transform)[5] = 1.0F;
	get_floats(transform)[10] = 1.0F;
	const auto shift =
		make_floats({ 2 }, numerical_type::float32, 0.0F, context);
	const auto weight = make_floats({}, numerical_type::float32, 0.5F, context);
	const auto radial =
		make_floats({ n / 2 + 1 }, numerical_type::float32, 1.0F, context);
	const auto epsilon =
		static_cast<double>(std::numeric_limits<float>::epsilon());
	const std::size_t inserted = 1 * (N / 2 + 1);
	const auto nearest = em::gridding_window::nearest();

	SECTION( "weights of the frequencies" )
	{
		// W = 0.25 enters the denominator only.
		const auto spectrum = make_floats(
			{ n, n / 2 + 1 },
			numerical_type::float32,
			0.25F,
			context
		);
		const std::vector<const_array_ref> inputs = {
			numerator, denominator, slice, spectrum, transform, shift,
			weight, radial
		};
		const auto weighting = cuda::slice_insertion_weighting::spectrum();
		const auto numerators = cuda::measure_slice_insertion_distances(
			make_span(inputs), nearest, 0, weighting
		);
		const auto denominators = cuda::measure_slice_insertion_distances(
			make_span(inputs), nearest, 1, weighting
		);
		CHECK( numerators[inserted] == (2.0 + 64.0) * epsilon * (4.0 + 3.0) );
		CHECK(
			denominators[inserted] ==
			(2.0 + 64.0) * epsilon * (2.0 + 0.5 * 0.25)
		);
	}
	SECTION( "a CTF" )
	{
		// c and its distance delta at k = (0, 1): the moduli take
		// |c| + delta, and the distances add delta.
		const em::ctf_optics optics(300.0, 2.7, 0.1);
		const double pixel_size = 2.0;
		// The parameters as the float input holds them.
		const std::array<double, 4> parameters = {{
			9000.0,
			11000.0,
			static_cast<double>(0.3F),
			static_cast<double>(0.1F)
		}};
		auto ctf = make_floats({ 4 }, numerical_type::float32, 0.0F, context);
		for (std::size_t i = 0; i < 4; ++i)
		{
			get_floats(ctf)[i] = static_cast<float>(parameters[i]);
		}
		const std::vector<const_array_ref> inputs = {
			numerator, denominator, slice, transform, shift, ctf, weight,
			radial
		};
		const auto weighting =
			cuda::slice_insertion_weighting::ctf(optics, pixel_size);
		const auto numerators = cuda::measure_slice_insertion_distances(
			make_span(inputs), nearest, 0, weighting
		);
		const auto denominators = cuda::measure_slice_insertion_distances(
			make_span(inputs), nearest, 1, weighting
		);

		const auto coefficients =
			em::make_ctf_phase_coefficients(optics, pixel_size, n);
		const portable::contrast_transfer_function_2d<float> function(
			coefficients,
			parameters[0],
			parameters[1],
			parameters[2],
			parameters[3]
		);
		const auto c = std::abs(static_cast<double>(function(0.0F, 1.0F)));
		const auto delta = cuda::ctf_distance(
			numerical_type::float32,
			coefficients,
			2,
			parameters
		)(0.0, 1.0);
		REQUIRE( delta > 0.0 );
		const auto a = c + delta;
		const auto expected_numerator =
			(2.0 + 64.0) * epsilon * (4.0 + 0.5 * a * 6.0) +
			0.5 * delta * 6.0;
		const auto expected_denominator =
			(2.0 + 64.0) * epsilon * (2.0 + 0.5 * a * a) +
			0.5 * delta * (2.0 * c + delta);
		CHECK(
			std::abs(numerators[inserted] - expected_numerator) <=
			1e-12 * expected_numerator
		);
		CHECK(
			std::abs(denominators[inserted] - expected_denominator) <=
			1e-12 * expected_denominator
		);
	}
}
