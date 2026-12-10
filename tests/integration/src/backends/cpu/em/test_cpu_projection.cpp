// SPDX-License-Identifier: GPL-3.0-only

// The projection cases that compare bits, which only the CPU promises:
// the order of its sums is the same for every split of the work.

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "em/fixtures/projection_fixture.hpp"

#include <rexlib/em/functional/projection.hpp>

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/em/functional/reconstruction.hpp>
#include <rexlib/em/functional/spectrum.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/fourier.hpp>
#include <rexlib/functional/view.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <random>
#include <stdexcept>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::test::projection_cases;

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices should give every volume and transform of a batch the "
	"bits of its own call, in float32 and into the output it is given",
	"[em_projection][cpu]"
)
{
	const std::size_t n = 8;
	const std::size_t volume_extent = 12;
	const auto h = n / 2 + 1;
	const auto volume_h = volume_extent / 2 + 1;
	const auto window = em::gridding_window::linear();
	const std::vector<transform_type> transforms = {
		make_transform(identity, 0.5, 0),
		make_transform(skewed, 1.3, -0.7),
		make_transform({{ 0, 0, 1, 0, 1, 0, 1, 0, 0 }}, -2.25, 0.5)
	};
	const auto radial_weights = make_array<float>({ h }, make_values(h, 23));

	std::vector<complex_list_type> spectra;
	complex_list_type stacked;
	for (unsigned seed = 0; seed < 2; ++seed)
	{
		spectra.push_back(
			read_complex<float>(
				make_volume_spectrum<float>(volume_extent, 29 + seed)
			)
		);
		stacked.insert(
			stacked.end(), spectra.back().begin(), spectra.back().end()
		);
	}

	auto out = empty(
		make_descriptor({ 2, 3, n, h }, numerical_type::complex_float32),
		memory_resource_affinity::device,
		context
	);
	const auto slices = em::extract_slices(
		make_complex_array<float>(
			{ 2, 1, volume_extent, volume_extent, volume_h }, stacked
		),
		make_transforms<float>(transforms),
		radial_weights,
		n,
		window,
		context,
		&out
	);

	REQUIRE( slices.get_storage() == out.get_storage() );
	const auto result = read_complex<float>(slices);
	REQUIRE( result.size() == 2 * 3 * n * h );
	for (std::size_t v = 0; v < 2; ++v)
	for (std::size_t t = 0; t < 3; ++t)
	{
		const auto single = read_complex<float>(
			em::extract_slices(
				make_complex_array<float>(
					{ volume_extent, volume_extent, volume_h }, spectra[v]
				),
				make_transforms<float>({ transforms[t] }),
				radial_weights,
				n,
				window,
				context
			)
		);
		REQUIRE( single.size() == n * h );
		const auto first = result.begin() +
			static_cast<std::ptrdiff_t>((v * 3 + t) * n * h);
		INFO( "volume " << v << " transform " << t );
		CHECK( std::equal(single.begin(), single.end(), first) );
	}
}

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices should give the same slices whether the slices of a "
	"batch or the rows of a slice are spread over the threads",
	"[em_projection][cpu]"
)
{
	const std::size_t n = 64;
	const std::size_t volume_extent = 64;
	const auto h = n / 2 + 1;
	const auto window = em::gridding_window::linear();
	const std::size_t count = 48;
	std::vector<transform_type> transforms;
	for (std::size_t b = 0; b < count; ++b)
	{
		auto matrix = skewed;
		matrix[0] += 0.01 * static_cast<double>(b);
		transforms.push_back(make_transform(matrix, 0.25, -0.5));
	}
	const auto volume = make_volume_spectrum<double>(volume_extent, 41);
	const auto radial_weights =
		make_array<double>({ h }, std::vector<double>(h, 1.0));

	const auto batch = read_complex<double>(
		em::extract_slices(
			volume,
			make_transforms<double>(transforms),
			radial_weights,
			n,
			window,
			context
		)
	);

	REQUIRE( batch.size() == count * n * h );
	for (const std::size_t b : { std::size_t(0), count / 2, count - 1 })
	{
		const auto single = read_complex<double>(
			em::extract_slices(
				volume,
				make_transforms<double>({ transforms[b] }),
				radial_weights,
				n,
				window,
				context
			)
		);
		const auto first =
			batch.begin() + static_cast<std::ptrdiff_t>(b * n * h);
		INFO( "slice " << b );
		CHECK( std::equal(single.begin(), single.end(), first) );
	}
}
