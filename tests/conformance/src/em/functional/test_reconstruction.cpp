// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/functional/reconstruction.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/functional/spectrum.hpp>

#include "../fixtures/reconstruction_fixture.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/functional/arithmetic.hpp>
#include <rexlib/functional/compare.hpp>
#include <rexlib/functional/complex.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/fourier.hpp>
#include <rexlib/functional/reshaping.hpp>
#include <rexlib/functional/selection.hpp>
#include <rexlib/functional/view.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <initializer_list>
#include <cstddef>
#include <limits>
#include <numeric>
#include <ostream>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::test::reconstruction_cases;

TEST_CASE_METHOD(
	reconstruction_fixture,
	"insert_slices should place the spectrum of a projection along z on the "
	"central plane of the spectrum of the volume",
	"[em_reconstruction]"
)
{
	const std::size_t n = GENERATE(7, 8);
	INFO( "n = " << n );
	const auto volume = make_volume(n, 11);

	const auto result = insert(
		project_along_z(volume, n),
		{ n, n },
		make_transform(identity, 0, 0),
		{ 3, 4 },
		n,
		em::gridding_window::nearest()
	);

	check_plane_of_spectrum(
		result,
		transform_volume(volume, n),
		n,
		[](std::size_t z, std::size_t, std::size_t) { return z == 0; }
	);
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"insert_slices should map the image axes through the rows of the "
	"transform",
	"[em_reconstruction]"
)
{
	// The image x is the volume z and the image y is the volume y, so the
	// projection runs along the volume x and the plane is x = 0.
	const std::size_t n = GENERATE(7, 8);
	INFO( "n = " << n );
	const auto volume = make_volume(n, 12);
	const std::array<double, 9> swap_x_and_z = {{ 0, 0, 1, 0, 1, 0, 1, 0, 0 }};

	const auto result = insert(
		project_along_x(volume, n),
		{ n, n },
		make_transform(swap_x_and_z, 0, 0),
		{ 3, 4 },
		n,
		em::gridding_window::nearest()
	);

	check_plane_of_spectrum(
		result,
		transform_volume(volume, n),
		n,
		[](std::size_t, std::size_t, std::size_t x) { return x == 0; }
	);
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"insert_slices should undo the shift of a projection given in the "
	"transform",
	"[em_reconstruction]"
)
{
	const std::size_t n = GENERATE(7, 8);
	INFO( "n = " << n );
	const auto image = project_along_z(make_volume(n, 13), n);

	const auto centred = insert(
		image,
		{ n, n },
		make_transform(identity, 0, 0),
		{ 3, 4 },
		n,
		em::gridding_window::nearest()
	);
	const auto shifted = insert(
		shift_image(image, n, 2, n - 3),
		{ n, n },
		make_transform(identity, 2, -3),
		{ 3, 4 },
		n,
		em::gridding_window::nearest()
	);

	CHECK( shifted.get_denominator() == centred.get_denominator() );
	for (std::size_t i = 0; i < centred.get_numerator().size(); ++i)
	{
		INFO( "element " << i );
		CHECK(
			std::abs(shifted.get_numerator()[i] - centred.get_numerator()[i])
				<= 1e-9
		);
	}
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"insert_slices should accumulate the half spectrum of a real volume",
	"[em_reconstruction]"
)
{
	// A voxel whose x frequency is 0, or half an even extent, is the
	// conjugate of the voxel at the opposite y and z.
	const std::size_t n = GENERATE(7, 8);
	INFO( "n = " << n );
	const auto h = n / 2 + 1;
	// A turn of 30 degrees about z, then one about x.
	const auto c = std::sqrt(0.75);
	const std::array<double, 9> tilted = {{
		c, 0.5 * c, 0.25, -0.5, c * c, 0.5 * c, 0, -0.5, c
	}};

	const auto result = insert(
		project_along_z(make_volume(n, 14), n),
		{ n, n },
		make_transform(tilted, 0.75, -1.5),
		{ 3, 4 },
		n,
		em::gridding_window::linear()
	);

	std::vector<std::size_t> own_opposites = { 0 };
	if (n % 2 == 0)
	{
		own_opposites.push_back(n / 2);
	}
	for (const auto x : own_opposites)
	{
		std::size_t received = 0;
		for (std::size_t z = 0; z < n; ++z)
		for (std::size_t y = 0; y < n; ++y)
		{
			const auto index = (z * n + y) * h + x;
			const auto opposite = (((n - z) % n) * n + (n - y) % n) * h + x;
			INFO( "voxel (" << z << ", " << y << ", " << x << ")" );
			CHECK(
				std::abs(
					result.get_numerator()[index] -
					std::conj(result.get_numerator()[opposite])
				) <= 1e-9
			);
			CHECK(
				std::abs(
					result.get_denominator()[index] -
					result.get_denominator()[opposite]
				) <= 1e-12
			);
			if (result.get_denominator()[index] != 0.0)
			{
				++received;
			}
		}
		CHECK( received > n );
	}
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"insert_slices and the finishing operations should reconstruct a "
	"Gaussian blob from its projections",
	"[em_reconstruction]"
)
{
	// A Gaussian of width s projects onto a Gaussian of the same width in
	// any direction, so one image serves every orientation.
	const std::size_t n = 16;
	const std::size_t big = 32;
	const double width = 2.0;
	const auto centre = static_cast<double>(n / 2);
	std::vector<double> image(n * n);
	for (std::size_t y = 0; y < n; ++y)
	for (std::size_t x = 0; x < n; ++x)
	{
		const auto dx = static_cast<double>(x) - centre;
		const auto dy = static_cast<double>(y) - centre;
		image[y * n + x] = std::exp(-(dx * dx + dy * dy) / (2 * width * width));
	}

	std::mt19937 engine(14);
	const std::size_t count = 400;
	std::vector<double> transforms;
	for (std::size_t b = 0; b < count; ++b)
	{
		const auto rows = make_transform(random_rotation(engine), 0, 0);
		transforms.insert(transforms.end(), rows.begin(), rows.end());
	}

	const auto window = em::gridding_window::linear();
	const auto result = insert(
		image,
		{ n, n },
		transforms,
		{ count, 3, 4 },
		big,
		window
	);

	// The denominator, floored at a thousandth of the average of its shell,
	// and a quotient of 0 beyond the last shell.
	const extent_list_type volume = { big, big, big / 2 + 1 };
	auto numerator = make_array(context, volume, result.get_numerator());
	const auto denominator =
		make_array(context, volume, result.get_denominator());
	const auto one = make_array(context, { 1 }, std::vector<double>{ 1.0 });
	const auto zero = make_array(context, { 1 }, std::vector<double>{ 0.0 });
	const auto thousandth =
		make_array(context, { 1 }, std::vector<double>{ 1e-3 });
	const auto floor = em::radial_half_spectrum_3d(
		multiply(
			em::half_spectrum_radial_average_3d(denominator, context),
			thousandth,
			context
		),
		big,
		context
	);
	const auto inside = greater(floor, zero, context);
	const auto weights = maximum(denominator, floor, context);
	const auto divisor = where(inside, weights, one, context);

	auto real_part = real(numerator);
	auto imaginary_part = imag(numerator);
	for (auto *part : { &real_part, &imaginary_part })
	{
		divide(*part, divisor, context, part);
		where(inside, *part, zero, context, part);
	}

	auto padded = irfft3(numerator, big, context);
	const auto start = static_cast<std::ptrdiff_t>(big / 2 - n / 2);
	const std::array<dynamic_subscript, 3> box = {{
		slice(start, n, 1), slice(start, n, 1), slice(start, n, 1)
	}};
	const auto reconstruction = read_array<double>(
		context,
		em::correct_gridding_3d(
			subarray(padded, make_span(box)),
			window,
			big,
			context
		)
	);

	// The correlation with the blob over the box of the images.
	REQUIRE( reconstruction.size() == n * n * n );
	double product = 0.0;
	double reconstruction_norm = 0.0;
	double blob_norm = 0.0;
	for (std::size_t z = 0; z < n; ++z)
	for (std::size_t y = 0; y < n; ++y)
	for (std::size_t x = 0; x < n; ++x)
	{
		const auto dz = static_cast<double>(z) - centre;
		const auto dy = static_cast<double>(y) - centre;
		const auto dx = static_cast<double>(x) - centre;
		const auto blob = std::exp(
			-(dx * dx + dy * dy + dz * dz) / (2 * width * width)
		);
		const auto value = reconstruction[(z * n + y) * n + x];
		product += value * blob;
		reconstruction_norm += value * value;
		blob_norm += blob * blob;
	}
	const auto correlation =
		product / std::sqrt(reconstruction_norm * blob_norm);

	INFO( "correlation " << correlation );
	CHECK( correlation > 0.99 );
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"insert_slices should insert every image at every transform it "
	"broadcasts with",
	"[em_reconstruction]"
)
{
	const std::size_t n = GENERATE(7, 8);
	const std::size_t big = 2 * n;
	const std::size_t image_count = 3;
	const std::size_t transform_count = 2;
	const auto window = em::gridding_window::linear();
	INFO( "n = " << n );

	std::mt19937 engine(29);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	std::vector<double> images(image_count * n * n);
	for (auto &value : images)
	{
		value = unit(engine);
	}
	std::vector<double> transforms;
	for (std::size_t r = 0; r < transform_count; ++r)
	{
		const auto transform = make_transform(
			random_rotation(engine), unit(engine), unit(engine)
		);
		transforms.insert(
			transforms.end(), transform.begin(), transform.end()
		);
	}

	const auto together = insert(
		images,
		{ image_count, 1, n, n },
		transforms,
		{ transform_count, 3, 4 },
		big,
		window
	);

	std::vector<complex_type> numerator(together.get_numerator().size());
	std::vector<double> denominator(together.get_denominator().size());
	for (std::size_t i = 0; i < image_count; ++i)
	for (std::size_t r = 0; r < transform_count; ++r)
	{
		const auto one = insert(
			std::vector<double>(
				images.begin() + i * n * n, images.begin() + (i + 1) * n * n
			),
			{ n, n },
			std::vector<double>(
				transforms.begin() + r * 12, transforms.begin() + (r + 1) * 12
			),
			{ 3, 4 },
			big,
			window
		);
		for (std::size_t v = 0; v < numerator.size(); ++v)
		{
			numerator[v] += one.get_numerator()[v];
			denominator[v] += one.get_denominator()[v];
		}
	}

	for (std::size_t v = 0; v < numerator.size(); ++v)
	{
		INFO( "element " << v );
		CHECK( std::abs(together.get_numerator()[v] - numerator[v]) <= 1e-9 );
		CHECK(
			std::abs(together.get_denominator()[v] - denominator[v]) <= 1e-12
		);
	}
}

TEMPLATE_TEST_CASE_METHOD(
	typed_hypothesis_fixture,
	"the insertions should insert a table of images, transforms and shifts "
	"as its hypotheses one by one, each with its shift in its transform "
	"and its weight in its radial weights",
	"[em_reconstruction]",
	double,
	float
)
{
	const auto kind = GENERATE(
		insertion_kind::plain, insertion_kind::weighted, insertion_kind::ctf
	);
	const std::size_t n = GENERATE(7, 8);
	const auto window = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(2.0, 9.0)
	);
	// One image and one shift per transform, a table of them, and each of
	// the two into two volumes.
	const auto counts = GENERATE(
		count_list_type{{ 1, 1, 3, 1 }},
		count_list_type{{ 1, 2, 3, 2 }},
		count_list_type{{ 2, 1, 3, 1 }},
		count_list_type{{ 2, 2, 2, 2 }}
	);
	INFO(
		kind << ", n = " << n << ", window " << window.get_profile()
		<< ", counts (" << counts[0] << ", " << counts[1] << ", "
		<< counts[2] << ", " << counts[3] << ")"
	);
	const std::size_t big = 2 * n;
	hypothesis_table table(kind, n, counts, 61);
	table.get_weights()[1] = -0.75;
	const auto initial =
		make_accumulators(counts[0] * big * big * (big / 2 + 1), 62);

	const auto result = this->template insert_table<TestType>(
		table, initial, big, window
	);
	const auto expected = this->template insert_folded<TestType>(
		table, initial, big, window
	);

	const auto tolerance =
		std::is_same<TestType, float>::value ? 2e-4 : 1e-10;
	CHECK( measure_gap(result, expected) < tolerance );
}

TEST_CASE_METHOD(
	hypothesis_fixture,
	"the insertions should not read an image whose weights are all 0, and "
	"should give the other hypotheses the sums of the call without it",
	"[em_reconstruction]"
)
{
	const auto kind = GENERATE(
		insertion_kind::plain, insertion_kind::weighted, insertion_kind::ctf
	);
	INFO( kind );
	const std::size_t n = 8;
	const std::size_t h = n / 2 + 1;
	const std::size_t big = 16;
	const auto window = em::gridding_window::linear();
	const auto not_a_number = std::numeric_limits<double>::quiet_NaN();
	// Three images at two transforms under two shifts. The weights of the
	// second image are 0, and so is one weight of the first image.
	hypothesis_table table(kind, n, {{ 1, 3, 2, 2 }}, 63);
	std::fill_n(table.get_weights().begin() + 4, 4, 0.0);
	table.get_weights()[1] = 0.0;
	const auto initial = make_accumulators(big * big * (big / 2 + 1), 64);

	const auto expected = insert_table<float>(
		table.select({ 0 }, { 0, 2 }, all_of(2), all_of(2)),
		initial,
		big,
		window
	);

	std::fill_n(
		table.get_slices().begin() + static_cast<std::ptrdiff_t>(n * h),
		n * h,
		complex_type(not_a_number, not_a_number)
	);
	std::fill_n(
		table.get_radial().begin() + static_cast<std::ptrdiff_t>(h),
		h,
		not_a_number
	);
	std::fill_n(
		table.get_extra().begin() +
			static_cast<std::ptrdiff_t>(table.get_extra_size()),
		table.get_extra_size(),
		not_a_number
	);
	const auto result = insert_table<float>(table, initial, big, window);

	CHECK( measure_gap(result, expected) < 2e-4 );
}

TEST_CASE_METHOD(
	hypothesis_fixture,
	"insert_slices should not read a slice whose weight is 0 when every "
	"transform has one slice, and should give the others the sums of the "
	"call without it",
	"[em_reconstruction]"
)
{
	const std::size_t n = 8;
	const std::size_t h = n / 2 + 1;
	const std::size_t big = 16;
	const auto window = em::gridding_window::linear();
	const auto not_a_number = std::numeric_limits<double>::quiet_NaN();
	// The images, the transforms and the shifts of a table, paired: three
	// slices, each with its transform, its shift and its radial weights.
	hypothesis_table data(insertion_kind::plain, n, {{ 1, 3, 3, 3 }}, 65);
	const std::vector<double> weights = { 1.25, 0.0, -0.5 };
	const auto initial = make_accumulators(big * big * (big / 2 + 1), 66);
	const extent_list_type volume = { big, big, big / 2 + 1 };

	const auto insert_paired = [&](
		const hypothesis_table &slices,
		const std::vector<double> &slice_weights
	)
	{
		const auto count = slice_weights.size();
		const auto result = em::insert_slices(
			make_complex<double>(volume, initial.get_numerator()),
			make_real<double>(volume, initial.get_denominator()),
			make_complex<double>({ count, n, h }, slices.get_slices()),
			make_real<double>({ count, 3, 4 }, slices.get_transforms()),
			make_real<double>({ count, 2 }, slices.get_shifts()),
			make_real<double>({ count }, slice_weights),
			make_real<double>({ count, h }, slices.get_radial()),
			window,
			context
		);
		return read_accumulators<double>(result.first, result.second);
	};

	const auto expected = insert_paired(
		data.select({ 0 }, { 0, 2 }, { 0, 2 }, { 0, 2 }), { 1.25, -0.5 }
	);

	std::fill_n(
		data.get_slices().begin() + static_cast<std::ptrdiff_t>(n * h),
		n * h,
		complex_type(not_a_number, not_a_number)
	);
	std::fill_n(
		data.get_radial().begin() + static_cast<std::ptrdiff_t>(h),
		h,
		not_a_number
	);
	const auto result = insert_paired(data, weights);

	CHECK( measure_gap(result, expected) < 1e-10 );
}

TEST_CASE_METHOD(
	hypothesis_fixture,
	"the insertions should leave the accumulators as they are when every "
	"weight is 0",
	"[em_reconstruction]"
)
{
	const auto kind = GENERATE(
		insertion_kind::plain, insertion_kind::weighted, insertion_kind::ctf
	);
	const auto counts = GENERATE(
		count_list_type{{ 1, 1, 3, 1 }}, count_list_type{{ 2, 2, 3, 2 }}
	);
	INFO( kind << ", " << counts[1] << " images" );
	const std::size_t big = 16;
	hypothesis_table table(kind, 8, counts, 67);
	std::fill(table.get_weights().begin(), table.get_weights().end(), 0.0);
	const auto initial =
		make_accumulators(counts[0] * big * big * (big / 2 + 1), 68);

	const auto result = insert_table<double>(
		table, initial, big, em::gridding_window::linear()
	);

	CHECK( have_same_bits(result, initial) );
}

TEST_CASE_METHOD(
	hypothesis_fixture,
	"the insertions should give no accumulators for a batch without any",
	"[em_reconstruction]"
)
{
	const auto kind = GENERATE(
		insertion_kind::plain, insertion_kind::weighted, insertion_kind::ctf
	);
	const auto counts = GENERATE(
		count_list_type{{ 0, 1, 3, 1 }}, count_list_type{{ 0, 2, 3, 2 }}
	);
	INFO( kind << ", " << counts[1] << " images" );
	const hypothesis_table table(kind, 8, counts, 69);

	const auto result = insert_table<double>(
		table, make_accumulators(0, 70), 16, em::gridding_window::linear()
	);

	CHECK( result.get_numerator().empty() );
	CHECK( result.get_denominator().empty() );
}

TEST_CASE_METHOD(
	hypothesis_fixture,
	"the insertions should give the same sums in place, and for a table "
	"split along its transforms across calls",
	"[em_reconstruction]"
)
{
	const auto kind = GENERATE(
		insertion_kind::plain, insertion_kind::weighted, insertion_kind::ctf
	);
	INFO( kind );
	const std::size_t big = 16;
	const count_list_type counts = {{ 2, 2, 4, 2 }};
	const auto window = em::gridding_window::linear();
	const hypothesis_table table(kind, 8, counts, 69);
	const auto initial =
		make_accumulators(counts[0] * big * big * (big / 2 + 1), 70);

	const auto whole = insert_table<float>(table, initial, big, window);

	auto inputs = make_inputs<float>(table, initial, big);
	call(kind, inputs, window, true);
	CHECK(
		measure_gap(read_accumulators<float>(inputs[0], inputs[1]), whole) <
		2e-4
	);

	auto split = initial;
	for (const auto &transforms : {
		index_list_type{ 0, 1 }, index_list_type{ 2, 3 }
	})
	{
		split = insert_table<float>(
			table.select(all_of(2), all_of(2), transforms, all_of(2)),
			split,
			big,
			window
		);
	}
	CHECK( measure_gap(split, whole) < 2e-4 );
}

TEST_CASE_METHOD(
	hypothesis_fixture,
	"the insertions should reject shifts and weights of the wrong shape or "
	"precision",
	"[em_reconstruction]"
)
{
	const auto kind = GENERATE(
		insertion_kind::plain, insertion_kind::weighted, insertion_kind::ctf
	);
	INFO( kind );
	const std::size_t big = 8;
	const auto window = em::gridding_window::linear();
	const hypothesis_table table(kind, 8, {{ 1, 2, 2, 2 }}, 71);
	const auto initial = make_accumulators(big * big * (big / 2 + 1), 72);
	auto inputs = make_inputs<float>(table, initial, big);
	const auto shift_position = shift_position_of(kind);
	const auto weight_position = weight_position_of(kind);
	const auto accepted = call(kind, inputs, window, false);
	CHECK( accepted.first.get_storage() != nullptr );

	SECTION( "shifts without two components" )
	{
		inputs[shift_position] = make_real<float>({ 2, 3 }, {});
		CHECK_THROWS_AS(
			call(kind, inputs, window, false), std::invalid_argument
		);
	}

	SECTION( "shifts that do not broadcast" )
	{
		inputs[shift_position] = make_real<float>({ 3, 2 }, {});
		CHECK_THROWS_AS(
			call(kind, inputs, window, false), std::invalid_argument
		);
	}

	SECTION( "shifts of another precision" )
	{
		inputs[shift_position] = make_real<double>({ 2, 2 }, {});
		CHECK_THROWS_AS(
			call(kind, inputs, window, false), std::invalid_argument
		);
	}

	SECTION( "weights that do not broadcast" )
	{
		inputs[weight_position] = make_real<float>({ 1, 3, 2, 2 }, {});
		CHECK_THROWS_AS(
			call(kind, inputs, window, false), std::invalid_argument
		);
	}

	SECTION( "weights of another precision" )
	{
		inputs[weight_position] = make_real<double>({ 1, 2, 2, 2 }, {});
		CHECK_THROWS_AS(
			call(kind, inputs, window, false), std::invalid_argument
		);
	}

	SECTION( "complex weights" )
	{
		inputs[weight_position] = make_complex<float>({ 1, 2, 2, 2 }, {});
		CHECK_THROWS_AS(
			call(kind, inputs, window, false), std::invalid_argument
		);
	}
}

namespace
{

/**
 * @brief The Fourier transform of the profile of a window at a frequency,
 * 1 at 0.
 */
double window_transform(const em::gridding_window &window, double u)
{
	const double pi = 3.141592653589793;
	const auto sinc = [pi](double x)
	{
		return x == 0.0 ? 1.0 : std::sin(pi * x) / (pi * x);
	};

	switch (window.get_profile())
	{
	case em::gridding_profile::box:
		return sinc(u);
	case em::gridding_profile::triangle:
		return sinc(u) * sinc(u);
	case em::gridding_profile::kaiser_bessel:
		break;
	}

	const auto beta = window.get_shape();
	const auto angle = 2.0 * pi * window.get_half_width() * u;
	const auto argument = beta * beta - angle * angle;
	const auto root = std::sqrt(std::abs(argument));
	const auto value = root == 0.0
		? 1.0
		: (argument > 0.0 ? std::sinh(root) : std::sin(root)) / root;
	return value / (std::sinh(beta) / beta);
}

/**
 * @brief A volume of the given extents divided by the transform of a
 * window, on a grid of the given extent.
 */
std::vector<double> reference_correction(
	const std::vector<double> &volume,
	const extent_list_type &extents,
	const em::gridding_window &window,
	std::size_t grid_extent
)
{
	const auto factor = [&](std::size_t axis, std::size_t index)
	{
		const auto origin = static_cast<double>(extents[axis] / 2);
		const auto offset = static_cast<double>(index) - origin;
		return window_transform(
			window, offset / static_cast<double>(grid_extent)
		);
	};

	std::vector<double> result(volume.size());
	for (std::size_t i = 0; i < extents[0]; ++i)
	for (std::size_t j = 0; j < extents[1]; ++j)
	for (std::size_t k = 0; k < extents[2]; ++k)
	{
		const auto position = (i * extents[1] + j) * extents[2] + k;
		result[position] = volume[position] /
			(factor(0, i) * factor(1, j) * factor(2, k));
	}
	return result;
}

std::vector<double> make_ramp(std::size_t count)
{
	std::vector<double> values(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		values[i] = 1.0 + 0.25 * static_cast<double>(i % 37);
	}
	return values;
}

} // anonymous namespace

TEST_CASE_METHOD(
	reconstruction_fixture,
	"correct_gridding_3d should divide every element by the transform of "
	"the window at its frequency",
	"[em_reconstruction]"
)
{
	const auto window = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(2.0, 9.0)
	);
	const extent_list_type extents = { 4, 5, 6 };
	const auto volume = make_ramp(count_of(extents));

	const auto result = read_array<double>(
		context,
		em::correct_gridding_3d(
			make_array(context, extents, volume),
			window,
			16,
			context
		)
	);

	const auto expected =
		reference_correction(volume, extents, window, 16);
	REQUIRE( result.size() == expected.size() );
	for (std::size_t i = 0; i < result.size(); ++i)
	{
		INFO( "window " << window.get_profile() << ", element " << i );
		CHECK(
			std::abs(result[i] - expected[i]) <=
			1e-12 * std::abs(expected[i])
		);
	}
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"correct_gridding_3d should leave the origin of every axis as it is",
	"[em_reconstruction]"
)
{
	const extent_list_type extents = { 3, 4, 5 };
	std::vector<double> volume(count_of(extents), 1.0);

	const auto result = read_array<double>(
		context,
		em::correct_gridding_3d(
			make_array(context, extents, volume),
			em::gridding_window::kaiser_bessel(1.5, 6.0),
			8,
			context
		)
	);

	CHECK( result[(1 * 4 + 2) * 5 + 2] == 1.0 );
	CHECK( result[0] > 1.0 );
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"correct_gridding_3d should correct every volume of a batch in "
	"float32, into the output it is given",
	"[em_reconstruction]"
)
{
	const extent_list_type extents = { 2, 6, 6, 6 };
	const auto volume = make_ramp(count_of(extents));
	std::vector<float> input(volume.size());
	std::transform(
		volume.begin(),
		volume.end(),
		input.begin(),
		[](double value) { return static_cast<float>(value); }
	);
	auto out = make_array(
		context, extents, std::vector<float>(volume.size(), -1.0F)
	);

	const auto result = em::correct_gridding_3d(
		make_array(context, extents, input),
		em::gridding_window::linear(),
		12,
		context,
		&out
	);

	CHECK( result.get_storage() == out.get_storage() );
	const auto values = read_array<float>(context, out);
	for (std::size_t element = 0; element < 2; ++element)
	{
		const auto first = volume.begin() +
			static_cast<std::ptrdiff_t>(element * 216);
		const std::vector<double> single(first, first + 216);
		const auto expected = reference_correction(
			single, { 6, 6, 6 }, em::gridding_window::linear(), 12
		);
		for (std::size_t i = 0; i < 216; ++i)
		{
			const auto value = values[element * 216 + i];
			CHECK( std::abs(value - expected[i]) <= 1e-6 * expected[i] );
		}
	}
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"correct_gridding_3d should correct the centred crop of a larger "
	"volume",
	"[em_reconstruction]"
)
{
	const std::size_t big = 12;
	const std::size_t n = 6;
	const auto whole = make_ramp(big * big * big);
	auto padded = make_array(context, { big, big, big }, whole);
	const auto start = static_cast<std::ptrdiff_t>(big / 2 - n / 2);
	const std::array<dynamic_subscript, 3> centre = {{
		slice(start, n, 1), slice(start, n, 1), slice(start, n, 1)
	}};

	const auto result = read_array<double>(
		context,
		em::correct_gridding_3d(
			subarray(padded, make_span(centre)),
			em::gridding_window::linear(),
			big,
			context
		)
	);

	std::vector<double> crop;
	for (std::size_t z = 0; z < n; ++z)
	for (std::size_t y = 0; y < n; ++y)
	for (std::size_t x = 0; x < n; ++x)
	{
		const auto offset = static_cast<std::size_t>(start);
		crop.push_back(
			whole[((z + offset) * big + y + offset) * big + x + offset]
		);
	}
	const auto expected = reference_correction(
		crop, { n, n, n }, em::gridding_window::linear(), big
	);
	REQUIRE( result.size() == expected.size() );
	for (std::size_t i = 0; i < result.size(); ++i)
	{
		CHECK( std::abs(result[i] - expected[i]) <= 1e-12 * expected[i] );
	}
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"correct_gridding_3d should reject an image",
	"[em_reconstruction]"
)
{
	CHECK_THROWS_AS(
		em::correct_gridding_3d(
			make_array(context, { 4, 4 }, std::vector<double>(16, 1.0)),
			em::gridding_window::linear(),
			8,
			context
		),
		std::invalid_argument
	);
}
