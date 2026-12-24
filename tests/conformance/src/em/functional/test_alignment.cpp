// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/functional/alignment.hpp>

#include "../fixtures/alignment_fixture.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/core/layout/subscript_tags.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/em/functional/optics.hpp>
#include <rexlib/em/functional/projection.hpp>
#include <rexlib/em/functional/reconstruction.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/fourier.hpp>
#include <rexlib/functional/reshaping.hpp>
#include <rexlib/functional/view.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::test::alignment_cases;

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices_likelihood should add to every score the sum over the "
	"frequencies of 2 Re(conj(P) X) - |P|^2, with P the slice of "
	"extract_slices times the image of ctf_2d",
	"[em_alignment]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const auto padding = GENERATE(as<std::size_t>(), 1, 2);
	const auto window = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(1.5, 6.0)
	);
	search_case data(n, padding * n, {{ 2, 2, 2, 3 }}, 11);
	data.set_radial(make_cut_radial(n));

	const auto reference = compute_reference(data, window);

	// Outside the assertions, which a device without the operation skips.
	const auto wide = match_case<double>(data, window);
	const auto single = match_case<float>(data, window);

	CHECK( measure_gap(wide, reference) < 1e-11 );
	CHECK( measure_gap(single, reference) < 1e-4 );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices_likelihood should sum into a score the batch axes the "
	"scores lack or hold with an extent of one",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const count_list_type counts = {{ 2, 2, 3, 2 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, 2 * n, counts, 17);
	data.set_radial(make_cut_radial(n));
	data.set_scores(std::vector<double>(data.get_score_count(), 0.0));
	const auto reference = compute_reference(data, window);
	const auto &terms = reference.first;
	const auto term_of = [&] (
		std::size_t i,
		std::size_t k,
		std::size_t r,
		std::size_t s
	)
	{
		return terms[((i * counts[1] + k) * counts[2] + r) * counts[3] + s];
	};
	const auto magnitude = std::accumulate(
		reference.second.begin(), reference.second.end(), 0.0
	);
	auto inputs = make_inputs<double>(data);

	SECTION( "the volumes" )
	{
		const auto priors = make_values(counts[0] * counts[2] * counts[3], 3);
		inputs[0] = make_array<double>(
			{ counts[0], 1, counts[2], counts[3] }, priors
		);

		const auto scores = read_real<double>(match(inputs, window));

		REQUIRE( scores.size() == priors.size() );
		for (std::size_t i = 0; i < counts[0]; ++i)
		for (std::size_t r = 0; r < counts[2]; ++r)
		for (std::size_t s = 0; s < counts[3]; ++s)
		{
			const auto element = (i * counts[2] + r) * counts[3] + s;
			const auto expected =
				priors[element] + term_of(i, 0, r, s) + term_of(i, 1, r, s);
			CHECK( std::abs(scores[element] - expected) < 1e-11 * magnitude );
		}
	}

	SECTION( "the images and the shifts" )
	{
		const auto priors = make_values(counts[1] * counts[2], 5);
		inputs[0] = make_array<double>({ counts[1], counts[2], 1 }, priors);

		const auto scores = read_real<double>(match(inputs, window));

		REQUIRE( scores.size() == priors.size() );
		for (std::size_t k = 0; k < counts[1]; ++k)
		for (std::size_t r = 0; r < counts[2]; ++r)
		{
			auto expected = priors[k * counts[2] + r];
			for (std::size_t i = 0; i < counts[0]; ++i)
			for (std::size_t s = 0; s < counts[3]; ++s)
			{
				expected += term_of(i, k, r, s);
			}
			CHECK(
				std::abs(scores[k * counts[2] + r] - expected) <
				1e-11 * magnitude
			);
		}
	}

	SECTION( "every axis, into scores without axes" )
	{
		inputs[0] = make_array<double>({}, { 0.25 });

		const auto scores = read_real<double>(match(inputs, window));

		REQUIRE( scores.size() == 1 );
		const auto expected =
			0.25 + std::accumulate(terms.begin(), terms.end(), 0.0);
		CHECK( std::abs(scores[0] - expected) < 1e-11 * magnitude );
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices_likelihood should leave a score of minus infinity as it "
	"is, read none of its operands, and give the other scores what they have "
	"without it",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const count_list_type counts = {{ 2, 2, 2, 3 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 23);
	const auto reference = compute_reference(data, window);

	// Every score of the second volume, every shift of one image and
	// transform, and one score more.
	auto priors = data.get_scores();
	std::vector<bool> masked(priors.size(), false);
	for (std::size_t element = 0; element < priors.size(); ++element)
	{
		const auto s = element % counts[3];
		const auto r = element / counts[3] % counts[2];
		const auto k = element / (counts[3] * counts[2]) % counts[1];
		const auto i = element / (counts[3] * counts[2] * counts[1]);
		masked[element] =
			k == 1 ||
			(i == 1 && r == 0) ||
			(i == 0 && r == 1 && s == 2);
		if (masked[element])
		{
			priors[element] = minus_infinity;
		}
	}
	data.set_scores(priors);
	data.poison_volume(1);

	const auto scores = match_case<float>(data, window);

	REQUIRE( scores.size() == reference.first.size() );
	for (std::size_t element = 0; element < scores.size(); ++element)
	{
		INFO( "score " << element );
		if (masked[element])
		{
			CHECK( scores[element] == minus_infinity );
		}
		else
		{
			CHECK(
				std::abs(scores[element] - reference.first[element]) <
				1e-4 * (1.0 + reference.second[element])
			);
		}
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices_likelihood should evaluate a score that is not a number "
	"or is plus infinity",
	"[em_alignment]"
)
{
	const auto window = em::gridding_window::linear();
	search_case data(8, 8, {{ 1, 1, 1, 3 }}, 29);
	data.set_scores(
		{
			std::numeric_limits<double>::quiet_NaN(),
			std::numeric_limits<double>::infinity(),
			0.5
		}
	);

	const auto scores = match_case<double>(data, window);

	REQUIRE( scores.size() == 3 );
	CHECK( std::isnan(scores[0]) );
	CHECK( scores[1] == std::numeric_limits<double>::infinity() );
	CHECK( std::isfinite(scores[2]) );
	CHECK( scores[2] != 0.5 );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices_likelihood should give the scores to add to when every "
	"radial weight is 0",
	"[em_alignment]"
)
{
	const auto window = em::gridding_window::linear();
	search_case data(8, 8, {{ 2, 1, 2, 2 }}, 31);
	data.set_radial(std::vector<double>(5, 0.0));

	const auto scores = match_case<float>(data, window);

	const auto priors = read_real<float>(make_inputs<float>(data)[0]);
	CHECK( scores == priors );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices_likelihood should give the scores to add to when an axis "
	"they sum has no element, and no score when an axis of theirs has none",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const auto window = em::gridding_window::linear();
	search_case data(n, n, {{ 2, 1, 2, 2 }}, 37);
	auto inputs = make_inputs<float>(data);

	SECTION( "no transform to sum" )
	{
		const auto priors = make_single_values(4, 3);
		inputs[0] = make_array<float>({ 2, 1, 1, 2 }, priors);
		inputs[3] = make_array<float>({ 0, 1, 3, 4 }, {});

		const auto scores = read_real<float>(match(inputs, window));

		CHECK( scores == priors );
	}

	SECTION( "no image to sum" )
	{
		const auto priors = make_single_values(4, 5);
		inputs[0] = make_array<float>({ 1, 1, 2, 2 }, priors);
		inputs[1] = make_complex_array<float>(
			{ 0, 1, 1, 1, n, n / 2 + 1 }, {}
		);
		inputs[5] = make_array<float>({ 0, 1, 1, 1, 4 }, {});

		const auto scores = read_real<float>(match(inputs, window));

		CHECK( scores == priors );
	}

	SECTION( "no shift to sum" )
	{
		const auto priors = make_single_values(4, 7);
		inputs[0] = make_array<float>({ 2, 1, 2, 1 }, priors);
		inputs[4] = make_array<float>({ 0, 2 }, {});

		const auto scores = read_real<float>(match(inputs, window));

		CHECK( scores == priors );
	}

	SECTION( "no volume to sum" )
	{
		const auto priors = make_single_values(8, 9);
		inputs[0] = make_array<float>({ 2, 1, 2, 2 }, priors);
		inputs[2] = make_complex_array<float>(
			{ 0, 1, 1, n, n, n / 2 + 1 }, {}
		);

		const auto scores = read_real<float>(match(inputs, window));

		CHECK( scores == priors );
	}

	SECTION( "no transform, and a score for each" )
	{
		inputs[0] = make_array<float>({ 2, 1, 0, 2 }, {});
		inputs[3] = make_array<float>({ 0, 1, 3, 4 }, {});

		const auto scores = match(inputs, window);

		std::vector<std::size_t> extents;
		scores.get_descriptor().get_layout().get_extents(extents);
		CHECK( extents == std::vector<std::size_t>{ 2, 1, 0, 2 } );
		CHECK( read_real<float>(scores).empty() );
	}

	SECTION( "no image, and a score for each" )
	{
		inputs[0] = make_array<float>({ 0, 1, 2, 2 }, {});
		inputs[1] = make_complex_array<float>(
			{ 0, 1, 1, 1, n, n / 2 + 1 }, {}
		);
		inputs[5] = make_array<float>({ 0, 1, 1, 1, 4 }, {});

		CHECK( read_real<float>(match(inputs, window)).empty() );
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices_likelihood should score a shift as the same translation "
	"of the transform",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const count_list_type counts = {{ 2, 1, 2, 3 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, 2 * n, counts, 37);
	data.set_radial(make_cut_radial(n));
	const auto reference = compute_reference(data, window);
	auto inputs = make_inputs<double>(data);
	inputs[3] = make_array<double>(
		{ counts[2], counts[3], 3, 4 }, data.make_moved_transforms()
	);
	inputs[4] = make_array<double>({ 2 }, { 0.0, 0.0 });

	const auto moved = read_real<double>(match(inputs, window));

	CHECK( measure_gap(moved, reference) < 1e-11 );
	CHECK( measure_gap(match_case<double>(data, window), reference) < 1e-11 );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices_likelihood should score an image made from a slice "
	"highest at the transform and the shift it was made with",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 1, 1, 3, 3 }};
	const std::size_t own_transform = 1;
	const std::size_t own_shift = 2;
	const auto window = em::gridding_window::linear();
	search_case data(n, 2 * n, counts, 41);
	data.set_scores(std::vector<double>(data.get_score_count(), 0.0));
	auto inputs = make_inputs<double>(data);

	// The image is the slice of every transform and shift times the CTF,
	// of which the one at the chosen transform and shift is kept.
	const auto slices = read_complex<double>(
		em::extract_slices(
			inputs[2],
			make_array<double>(
				{ counts[2], counts[3], 3, 4 },
				data.make_moved_transforms()
			),
			make_array<double>({ h }, std::vector<double>(h, 1.0)),
			n,
			window,
			context
		)
	);
	const auto transfer = read_real<double>(
		em::ctf_2d(
			make_array<double>({ 4 }, data.get_ctf()),
			n,
			make_optics(),
			case_pixel_size,
			context
		)
	);
	complex_list_type image(n * h);
	const auto first = (own_transform * counts[3] + own_shift) * n * h;
	for (std::size_t position = 0; position < n * h; ++position)
	{
		image[position] = transfer[position] * slices[first + position];
	}
	inputs[1] = make_complex_array<double>({ n, h }, image);

	const auto scores = read_real<double>(match(inputs, window));

	const auto best = std::max_element(scores.begin(), scores.end());
	CHECK(
		static_cast<std::size_t>(best - scores.begin()) ==
		own_transform * counts[3] + own_shift
	);
	CHECK( *best > 0.0 );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"insert_ctf_slices should insert an image at the transform and the shift "
	"match_ctf_slices_likelihood scores highest as it inserts the image made "
	"without the shift",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const std::size_t big = 2 * n;
	const count_list_type counts = {{ 1, 1, 3, 3 }};
	const std::size_t own_transform = 2;
	const std::size_t own_shift = 1;
	const auto window = em::gridding_window::linear();
	search_case data(n, big, counts, 43);
	data.set_scores(std::vector<double>(data.get_score_count(), 0.0));
	auto inputs = make_inputs<double>(data);
	const auto unit_radial =
		make_array<double>({ h }, std::vector<double>(h, 1.0));
	const auto first_element =
		data.get_transforms().begin() +
		static_cast<std::ptrdiff_t>(12 * own_transform);
	const std::vector<double> own_matrix(first_element, first_element + 12);
	const auto first_component =
		data.get_shifts().begin() + static_cast<std::ptrdiff_t>(2 * own_shift);
	const std::vector<double> own_translation(
		first_component, first_component + 2
	);

	// The moved image is the slice at the chosen transform and shift
	// times the CTF, and the plain image the slice at the transform alone.
	const auto transfer = read_real<double>(
		em::ctf_2d(
			make_array<double>({ 4 }, data.get_ctf()),
			n,
			make_optics(),
			case_pixel_size,
			context
		)
	);
	const auto moved_slices = read_complex<double>(
		em::extract_slices(
			inputs[2],
			make_array<double>(
				{ counts[2], counts[3], 3, 4 },
				data.make_moved_transforms()
			),
			unit_radial,
			n,
			window,
			context
		)
	);
	const auto plain_slice = read_complex<double>(
		em::extract_slices(
			inputs[2],
			make_array<double>({ 3, 4 }, own_matrix),
			unit_radial,
			n,
			window,
			context
		)
	);
	complex_list_type moved_image(n * h);
	complex_list_type plain_image(n * h);
	const auto first = (own_transform * counts[3] + own_shift) * n * h;
	for (std::size_t position = 0; position < n * h; ++position)
	{
		moved_image[position] =
			transfer[position] * moved_slices[first + position];
		plain_image[position] = transfer[position] * plain_slice[position];
	}

	inputs[1] = make_complex_array<double>({ n, h }, moved_image);
	const auto scores = read_real<double>(match(inputs, window));
	const auto best = static_cast<std::size_t>(
		std::max_element(scores.begin(), scores.end()) - scores.begin()
	);
	REQUIRE( best == own_transform * counts[3] + own_shift );

	const extent_list_type volume = { big, big, big / 2 + 1 };
	const auto insert = [&](
		const complex_list_type &image,
		const std::vector<double> &translation
	)
	{
		return em::insert_ctf_slices(
			zeros(
				make_descriptor(volume, numerical_type::complex_float64),
				memory_resource_affinity::device,
				context
			),
			zeros(
				make_descriptor(volume, numerical_type::float64),
				memory_resource_affinity::device,
				context
			),
			make_complex_array<double>({ n, h }, image),
			make_array<double>({ 3, 4 }, own_matrix),
			make_array<double>({ 2 }, translation),
			make_array<double>({ 4 }, data.get_ctf()),
			make_array<double>({}, { 1.0 }),
			unit_radial,
			window,
			make_optics(),
			case_pixel_size,
			context
		);
	};
	const auto moved = insert(moved_image, own_translation);
	const auto plain = insert(plain_image, { 0.0, 0.0 });

	const auto moved_numerator = read_complex<double>(moved.first);
	const auto plain_numerator = read_complex<double>(plain.first);
	double gap = 0.0;
	double largest = 0.0;
	for (std::size_t i = 0; i < moved_numerator.size(); ++i)
	{
		gap = std::max(gap, std::abs(moved_numerator[i] - plain_numerator[i]));
		largest = std::max(largest, std::abs(plain_numerator[i]));
	}
	CHECK( largest > 0.0 );
	CHECK( gap < 1e-10 * largest );
	CHECK(
		read_real<double>(moved.second) == read_real<double>(plain.second)
	);
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices_likelihood should give the same scores into the output "
	"it is given and in place",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const count_list_type counts = {{ 2, 2, 2, 2 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, 12, counts, 43);
	data.set_radial(make_cut_radial(n));
	const auto reference = compute_reference(data, window);
	auto inputs = make_inputs<float>(data);

	auto out = empty(
		make_descriptor(
			{ counts[0], counts[1], counts[2], counts[3] },
			numerical_type::float32
		),
		memory_resource_affinity::device,
		context
	);
	const auto given = match(inputs, window, &out);

	REQUIRE( given.get_storage() == out.get_storage() );
	CHECK( measure_gap(read_real<float>(given), reference) < 1e-4 );

	const auto in_place = match(inputs, window, &inputs[0]);

	REQUIRE( in_place.get_storage() == inputs[0].get_storage() );
	CHECK( measure_gap(read_real<float>(in_place), reference) < 1e-4 );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices_likelihood should keep the axes along which the scores "
	"to add to repeat one element",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const count_list_type counts = {{ 2, 1, 2, 3 }};
	const extent_list_type extents = {
		counts[0], counts[1], counts[2], counts[3]
	};
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 47);
	const std::vector<double> shared = { 0.5, -1.25, 2.0 };
	std::vector<double> repeated;
	for (std::size_t element = 0; element < data.get_score_count(); ++element)
	{
		repeated.push_back(shared[element % counts[3]]);
	}
	data.set_scores(repeated);
	const auto expected = match_case<float>(data, window);
	auto inputs = make_inputs<float>(data);
	auto priors = make_array<float>({ counts[3] }, shared);
	inputs[0] = broadcast_to(priors, make_span(extents));

	const auto scores = read_real<float>(match(inputs, window));

	CHECK( scores == expected );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices_likelihood should read views of every other element of "
	"larger arrays",
	"[em_alignment]"
)
{
	const std::size_t n = 6;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 2, 1, 2, 2 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 53);
	data.set_radial(make_cut_radial(n));
	const auto expected = match_case<double>(data, window);
	auto inputs = make_inputs<double>(data);

	// Scores (2, 1, 2, 2) within (2, 1, 2, 4), images (2, 1, 1, 1, 6, 4)
	// within (2, 1, 1, 1, 12, 8), shifts (2, 2) within (4, 4), CTF
	// parameters (2, 1, 1, 1, 4) within (2, 1, 1, 1, 8) and radial weights
	// (4) within (8).
	const auto spectra = read_complex<double>(inputs[1]);
	std::vector<double> wide_scores(2 * 2 * 4, 100.0);
	complex_list_type wide_images(2 * 12 * 8, complex_type(100.0));
	std::vector<double> wide_shifts(4 * 4, 100.0);
	std::vector<double> wide_ctf(2 * 8, 100.0);
	std::vector<double> wide_radial(2 * h, 100.0);
	for (std::size_t element = 0; element < 8; ++element)
	{
		wide_scores[element / 2 * 4 + 2 * (element % 2)] =
			data.get_scores()[element];
		wide_ctf[element / 4 * 8 + 2 * (element % 4)] =
			data.get_ctf()[element];
	}
	for (std::size_t i = 0; i < 2; ++i)
	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		wide_images[(i * 12 + 2 * row) * 8 + 2 * column] =
			spectra[(i * n + row) * h + column];
	}
	for (std::size_t s = 0; s < 2; ++s)
	for (std::size_t axis = 0; axis < 2; ++axis)
	{
		wide_shifts[2 * s * 4 + 2 * axis] = data.get_shifts()[2 * s + axis];
	}
	for (std::size_t shell = 0; shell < h; ++shell)
	{
		wide_radial[2 * shell] = data.get_radial()[shell];
	}

	auto scores = make_array<double>({ 2, 1, 2, 4 }, wide_scores);
	auto images =
		make_complex_array<double>({ 2, 1, 1, 1, 12, 8 }, wide_images);
	auto shifts = make_array<double>({ 4, 4 }, wide_shifts);
	auto ctf = make_array<double>({ 2, 1, 1, 1, 8 }, wide_ctf);
	auto radial = make_array<double>({ 2 * h }, wide_radial);
	const std::array<dynamic_subscript, 2> last_subscripts = {{
		dynamic_subscript(ellipsis()), slice(0, 2, 2)
	}};
	const std::array<dynamic_subscript, 3> image_subscripts = {{
		dynamic_subscript(ellipsis()), slice(0, n, 2), slice(0, h, 2)
	}};
	const std::array<dynamic_subscript, 2> shift_subscripts = {{
		slice(0, 2, 2), slice(0, 2, 2)
	}};
	const std::array<dynamic_subscript, 2> ctf_subscripts = {{
		dynamic_subscript(ellipsis()), slice(0, 4, 2)
	}};
	const std::array<dynamic_subscript, 1> radial_subscripts = {{
		slice(0, h, 2)
	}};
	inputs[0] = subarray(scores, make_span(last_subscripts));
	inputs[1] = subarray(images, make_span(image_subscripts));
	inputs[4] = subarray(shifts, make_span(shift_subscripts));
	inputs[5] = subarray(ctf, make_span(ctf_subscripts));
	inputs[6] = subarray(radial, make_span(radial_subscripts));

	const auto result = read_real<double>(match(inputs, window));

	CHECK( result == expected );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices_likelihood should reject operands of the wrong shape or "
	"precision, and a pixel size that is not positive",
	"[em_alignment]"
)
{
	const auto window = em::gridding_window::linear();
	const search_case data(8, 8, {{ 2, 1, 2, 2 }}, 59);
	auto inputs = make_inputs<float>(data);
	const auto accepted = match(inputs, window);
	CHECK( accepted.get_storage() != nullptr );

	SECTION( "scores that do not broadcast" )
	{
		inputs[0] = make_array<float>({ 3, 1, 2, 2 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "images that are not half spectra" )
	{
		inputs[1] = make_complex_array<float>({ 2, 1, 1, 1, 8, 8 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "volumes that are not cubic" )
	{
		inputs[2] = make_complex_array<float>({ 8, 6, 5 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "transforms that are not 3x4" )
	{
		inputs[3] = make_array<float>({ 2, 1, 4, 4 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "shifts without two components" )
	{
		inputs[4] = make_array<float>({ 2, 3 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "CTF parameters without four components" )
	{
		inputs[5] = make_array<float>({ 2, 1, 1, 1, 3 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "radial weights without a weight per shell" )
	{
		inputs[6] = make_array<float>({ 4 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "operands of another precision" )
	{
		inputs[4] = make_array<double>({ 2, 2 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "a pixel size of 0" )
	{
		CHECK_THROWS_AS(
			em::match_ctf_slices_likelihood(
				inputs[0],
				inputs[1],
				inputs[2],
				inputs[3],
				inputs[4],
				inputs[5],
				inputs[6],
				window,
				make_optics(),
				0.0,
				context
			),
			std::invalid_argument
		);
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should add to the sums of every shell the weight "
	"of the hypothesis times the sums over the frequencies of the shell of "
	"Re(conj(P) X) and of |P|^2, with P the slice of extract_slices times "
	"the image of ctf_2d",
	"[em_alignment]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const auto padding = GENERATE(as<std::size_t>(), 1, 2);
	const auto window = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(1.5, 6.0)
	);
	const count_list_type counts = {{ 2, 2, 2, 3 }};
	const extent_list_type batch = {
		counts[0], counts[1], counts[2], counts[3]
	};
	search_case data(n, padding * n, counts, 61);
	data.set_radial(make_cut_radial(n));
	const auto start = make_start(data, data.get_score_count(), 7);

	const auto expected = sum_terms(
		data,
		compute_shell_terms(data, window),
		{{ true, true, true, true }},
		start
	);

	// Outside the assertions, which a device without the operation skips.
	const auto wide = correlate_case<double>(data, batch, start, window);
	const auto single = correlate_case<float>(data, batch, start, window);

	CHECK( measure_shell_gap(wide, expected) < 1e-11 );
	CHECK( measure_shell_gap(single, expected) < 1e-4 );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should give, under a weight of 1, sums whose "
	"2 cross - power added over the shells is what "
	"match_ctf_slices_likelihood adds to a score",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 2, 2, 2, 3 }};
	const extent_list_type batch = {
		counts[0], counts[1], counts[2], counts[3]
	};
	const auto window = em::gridding_window::linear();
	search_case data(n, 2 * n, counts, 67);
	data.set_radial(make_cut_radial(n));
	const auto reference = compute_reference(data, window);
	const auto scores = match_case<double>(data, window);
	const auto &priors = data.get_scores();

	auto unit = data;
	unit.set_scores(std::vector<double>(data.get_score_count(), 1.0));
	const std::vector<double> zero(data.get_score_count() * h, 0.0);
	const auto sums =
		correlate_case<double>(unit, batch, { zero, zero }, window);

	REQUIRE( sums.first.size() == scores.size() * h );
	for (std::size_t element = 0; element < scores.size(); ++element)
	{
		double added = 0.0;
		for (std::size_t shell = 0; shell < h; ++shell)
		{
			added +=
				2.0 * sums.first[element * h + shell] -
				sums.second[element * h + shell];
		}
		INFO( "score " << element );
		CHECK(
			std::abs(priors[element] + added - scores[element]) <
			1e-11 * (1.0 + reference.second[element])
		);
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should sum into its accumulators the batch axes "
	"they lack or hold with an extent of one",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const count_list_type counts = {{ 2, 2, 3, 2 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, 2 * n, counts, 17);
	data.set_radial(make_cut_radial(n));
	const auto terms = compute_shell_terms(data, window);

	SECTION( "the volumes" )
	{
		const extent_list_type batch = { counts[0], 1, counts[2], counts[3] };
		const auto start = make_start(data, count_of(batch), 3);

		const auto sums = correlate_case<double>(data, batch, start, window);

		const auto expected =
			sum_terms(data, terms, {{ true, false, true, true }}, start);
		CHECK( measure_shell_gap(sums, expected) < 1e-11 );
	}

	SECTION( "the images and the shifts" )
	{
		const extent_list_type batch = { counts[1], counts[2], 1 };
		const auto start = make_start(data, count_of(batch), 5);

		const auto sums = correlate_case<double>(data, batch, start, window);

		const auto expected =
			sum_terms(data, terms, {{ false, true, true, false }}, start);
		CHECK( measure_shell_gap(sums, expected) < 1e-11 );
	}

	SECTION( "every axis, into accumulators without batch axes" )
	{
		const auto start = make_start(data, 1, 9);

		const auto sums = correlate_case<double>(data, {}, start, window);

		const auto expected =
			sum_terms(data, terms, {{ false, false, false, false }}, start);
		CHECK( measure_shell_gap(sums, expected) < 1e-11 );
		CHECK(
			measure_shell_gap(
				correlate_case<float>(data, {}, start, window), expected
			) < 1e-4
		);
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should add nothing for a hypothesis whose weight "
	"is 0 and read none of its operands",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 2, 2, 2, 3 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 71);
	const auto terms = compute_shell_terms(data, window);

	// Every hypothesis of the second volume, every shift of one image and
	// transform, and one hypothesis more. Half of the weights are -0.
	auto weights = data.get_scores();
	std::vector<bool> masked(weights.size(), false);
	for (std::size_t element = 0; element < weights.size(); ++element)
	{
		const auto s = element % counts[3];
		const auto r = element / counts[3] % counts[2];
		const auto k = element / (counts[3] * counts[2]) % counts[1];
		const auto i = element / (counts[3] * counts[2] * counts[1]);
		masked[element] =
			k == 1 ||
			(i == 1 && r == 0) ||
			(i == 0 && r == 1 && s == 2);
		if (masked[element])
		{
			weights[element] = element % 2 == 0 ? 0.0 : -0.0;
		}
	}
	data.set_scores(weights);
	data.poison_volume(1);

	SECTION( "with the sums the other hypotheses have without it" )
	{
		const extent_list_type batch = {
			counts[0], counts[1], counts[2], counts[3]
		};
		const auto start = make_start(data, data.get_score_count(), 3);
		const auto expected =
			sum_terms(data, terms, {{ true, true, true, true }}, start);

		const auto sums = correlate_case<float>(data, batch, start, window);

		REQUIRE( sums.first.size() == start.first.size() );
		for (std::size_t place = 0; place < sums.first.size(); ++place)
		{
			if (masked[place / h])
			{
				INFO( "element " << place / h << ", shell " << place % h );
				CHECK( sums.first[place] == start.first[place] );
				CHECK( sums.second[place] == start.second[place] );
			}
		}
		CHECK( measure_shell_gap(sums, expected) < 1e-4 );
	}

	SECTION( "among the hypotheses summed into an accumulator" )
	{
		const extent_list_type batch = { counts[0], 1, counts[2], 1 };
		const auto start = make_start(data, count_of(batch), 5);

		const auto sums = correlate_case<double>(data, batch, start, window);

		const auto expected =
			sum_terms(data, terms, {{ true, false, true, false }}, start);
		CHECK( measure_shell_gap(sums, expected) < 1e-11 );
	}

	SECTION( "leaving its accumulators as they are when every weight is 0" )
	{
		data.set_scores(std::vector<double>(data.get_score_count(), 0.0));
		data.poison_volume(0);
		const auto start = make_start(data, 1, 7);

		const auto sums = correlate_case<float>(data, {}, start, window);

		CHECK( sums.first == start.first );
		CHECK( sums.second == start.second );
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should multiply by a weight that is negative or "
	"is not a number",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 1, 1, 1, 3 }};
	const extent_list_type batch = { 3 };
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 73);
	const std::vector<double> zero(3 * h, 0.0);
	data.set_scores({ 1.0, 1.0, 1.0 });
	const auto unit =
		correlate_case<double>(data, batch, { zero, zero }, window);

	data.set_scores(
		{ std::numeric_limits<double>::quiet_NaN(), -2.0, 1.0 }
	);
	const auto sums =
		correlate_case<double>(data, batch, { zero, zero }, window);

	REQUIRE( sums.first.size() == 3 * h );
	for (std::size_t shell = 0; shell < h; ++shell)
	{
		INFO( "shell " << shell );
		CHECK( std::isnan(sums.first[shell]) );
		CHECK( std::isnan(sums.second[shell]) );
		CHECK( sums.first[h + shell] == -2.0 * unit.first[h + shell] );
		CHECK( sums.second[h + shell] == -2.0 * unit.second[h + shell] );
		CHECK( sums.first[2 * h + shell] == unit.first[2 * h + shell] );
		CHECK( sums.second[2 * h + shell] == unit.second[2 * h + shell] );
	}
	CHECK( unit.second[h + 1] > 0.0 );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should give its accumulators when every radial "
	"weight is 0",
	"[em_alignment]"
)
{
	const auto window = em::gridding_window::linear();
	const count_list_type counts = {{ 2, 1, 2, 2 }};
	search_case data(8, 8, counts, 31);
	data.set_radial(std::vector<double>(5, 0.0));
	const auto start = make_start(data, 4, 11);

	const auto sums =
		correlate_case<float>(data, { 2, 1, 2, 1 }, start, window);

	CHECK( sums.first == start.first );
	CHECK( sums.second == start.second );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should give its accumulators when an axis they "
	"sum has no element, and no sum when an axis of theirs has none",
	"[em_alignment]"
)
{
	const auto window = em::gridding_window::linear();
	search_case data(8, 8, {{ 2, 1, 2, 2 }}, 41);

	SECTION( "no transform to sum" )
	{
		const extent_list_type batch = { 2, 1, 1, 2 };
		const auto start = make_start(data, count_of(batch), 13);
		auto inputs = make_correlation_inputs<float>(data, batch, start);
		inputs[4] = make_array<float>({ 0, 1, 3, 4 }, {});
		inputs[7] = make_array<float>({ 2, 1, 0, 2 }, {});

		const auto sums = read_sums<float>(correlate(inputs, window));

		CHECK( sums.first == start.first );
		CHECK( sums.second == start.second );
	}

	SECTION( "no transform, and sums for each" )
	{
		const extent_list_type batch = { 2, 1, 0, 2 };
		auto inputs = make_correlation_inputs<float>(data, batch, {});
		inputs[4] = make_array<float>({ 0, 1, 3, 4 }, {});
		inputs[7] = make_array<float>({ 2, 1, 0, 2 }, {});

		const auto sums = read_sums<float>(correlate(inputs, window));

		CHECK( sums.first.empty() );
		CHECK( sums.second.empty() );
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should write its sums into the outputs it is "
	"given and in place",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 2, 2, 2, 2 }};
	const extent_list_type batch = { counts[0], 1, counts[2], 1 };
	const auto window = em::gridding_window::linear();
	search_case data(n, 12, counts, 79);
	data.set_radial(make_cut_radial(n));
	const auto start = make_start(data, count_of(batch), 13);
	const auto expected = sum_terms(
		data,
		compute_shell_terms(data, window),
		{{ true, false, true, false }},
		start
	);
	auto inputs = make_correlation_inputs<float>(data, batch, start);

	auto cross_out = empty(
		make_descriptor(
			{ counts[0], 1, counts[2], 1, h }, numerical_type::float32
		),
		memory_resource_affinity::device,
		context
	);
	auto power_out = empty(
		make_descriptor(
			{ counts[0], 1, counts[2], 1, h }, numerical_type::float32
		),
		memory_resource_affinity::device,
		context
	);
	const auto given = correlate(inputs, window, &cross_out, &power_out);

	REQUIRE( given.first.get_storage() == cross_out.get_storage() );
	REQUIRE( given.second.get_storage() == power_out.get_storage() );
	CHECK( measure_shell_gap(read_sums<float>(given), expected) < 1e-4 );
	CHECK( read_real<float>(inputs[0]) == start.first );

	const auto in_place = correlate(inputs, window, &inputs[0], &inputs[1]);

	REQUIRE( in_place.first.get_storage() == inputs[0].get_storage() );
	REQUIRE( in_place.second.get_storage() == inputs[1].get_storage() );
	CHECK( measure_shell_gap(read_sums<float>(in_place), expected) < 1e-4 );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should keep the axes along which its "
	"accumulators repeat one element",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 2, 1, 2, 3 }};
	const extent_list_type batch = {
		counts[0], counts[1], counts[2], counts[3]
	};
	const extent_list_type extents = {
		counts[0], counts[1], counts[2], counts[3], h
	};
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 47);
	const std::vector<double> shared = { 0.5, -1.25, 2.0, 0.0, 3.5 };
	std::vector<double> repeated;
	for (std::size_t place = 0; place < data.get_score_count() * h; ++place)
	{
		repeated.push_back(shared[place % h]);
	}
	const auto expected =
		correlate_case<float>(data, batch, { repeated, repeated }, window);

	auto inputs =
		make_correlation_inputs<float>(data, batch, { repeated, repeated });
	auto cross = make_array<float>({ h }, shared);
	auto power = make_array<float>({ h }, shared);
	inputs[0] = broadcast_to(cross, make_span(extents));
	inputs[1] = broadcast_to(power, make_span(extents));
	const auto sums = read_sums<float>(correlate(inputs, window));

	CHECK( sums == expected );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should read views of every other element of "
	"larger arrays",
	"[em_alignment]"
)
{
	const std::size_t n = 6;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 2, 1, 2, 2 }};
	const extent_list_type batch = { 2, 1, 2, 1 };
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 53);
	data.set_radial(make_cut_radial(n));
	const auto start = make_start(data, 4, 17);
	const auto expected = correlate_case<double>(data, batch, start, window);
	auto inputs = make_correlation_inputs<double>(data, batch, start);

	// Accumulators (2, 1, 2, 1, 4) within (2, 1, 2, 1, 8), images
	// (2, 1, 1, 1, 6, 4) within (2, 1, 1, 1, 12, 8), shifts (2, 2) within
	// (4, 4), CTF parameters (2, 1, 1, 1, 4) within (2, 1, 1, 1, 8),
	// weights (2, 1, 2, 2) within (2, 1, 2, 4) and radial weights (4)
	// within (8).
	const auto spectra = read_complex<double>(inputs[2]);
	std::vector<double> wide_cross(4 * 2 * h, 100.0);
	std::vector<double> wide_power(4 * 2 * h, 100.0);
	complex_list_type wide_images(2 * 12 * 8, complex_type(100.0));
	std::vector<double> wide_shifts(4 * 4, 100.0);
	std::vector<double> wide_ctf(2 * 8, 100.0);
	std::vector<double> wide_weights(2 * 2 * 4, 100.0);
	std::vector<double> wide_radial(2 * h, 100.0);
	for (std::size_t place = 0; place < 4 * h; ++place)
	{
		wide_cross[2 * place] = start.first[place];
		wide_power[2 * place] = start.second[place];
	}
	for (std::size_t element = 0; element < 8; ++element)
	{
		wide_weights[element / 2 * 4 + 2 * (element % 2)] =
			data.get_scores()[element];
		wide_ctf[element / 4 * 8 + 2 * (element % 4)] =
			data.get_ctf()[element];
	}
	for (std::size_t i = 0; i < 2; ++i)
	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		wide_images[(i * 12 + 2 * row) * 8 + 2 * column] =
			spectra[(i * n + row) * h + column];
	}
	for (std::size_t s = 0; s < 2; ++s)
	for (std::size_t axis = 0; axis < 2; ++axis)
	{
		wide_shifts[2 * s * 4 + 2 * axis] = data.get_shifts()[2 * s + axis];
	}
	for (std::size_t shell = 0; shell < h; ++shell)
	{
		wide_radial[2 * shell] = data.get_radial()[shell];
	}
	auto cross = make_array<double>({ 2, 1, 2, 1, 2 * h }, wide_cross);
	auto power = make_array<double>({ 2, 1, 2, 1, 2 * h }, wide_power);
	auto images =
		make_complex_array<double>({ 2, 1, 1, 1, 12, 8 }, wide_images);
	auto shifts = make_array<double>({ 4, 4 }, wide_shifts);
	auto ctf = make_array<double>({ 2, 1, 1, 1, 8 }, wide_ctf);
	auto weights = make_array<double>({ 2, 1, 2, 4 }, wide_weights);
	auto radial = make_array<double>({ 2 * h }, wide_radial);

	const std::array<dynamic_subscript, 2> shell_subscripts = {{
		dynamic_subscript(ellipsis()), slice(0, h, 2)
	}};
	const std::array<dynamic_subscript, 3> image_subscripts = {{
		dynamic_subscript(ellipsis()), slice(0, n, 2), slice(0, h, 2)
	}};
	const std::array<dynamic_subscript, 2> shift_subscripts = {{
		slice(0, 2, 2), slice(0, 2, 2)
	}};
	const std::array<dynamic_subscript, 2> ctf_subscripts = {{
		dynamic_subscript(ellipsis()), slice(0, 4, 2)
	}};
	const std::array<dynamic_subscript, 2> weight_subscripts = {{
		dynamic_subscript(ellipsis()), slice(0, 2, 2)
	}};
	inputs[0] = subarray(cross, make_span(shell_subscripts));
	inputs[1] = subarray(power, make_span(shell_subscripts));
	inputs[2] = subarray(images, make_span(image_subscripts));
	inputs[5] = subarray(shifts, make_span(shift_subscripts));
	inputs[6] = subarray(ctf, make_span(ctf_subscripts));
	inputs[7] = subarray(weights, make_span(weight_subscripts));
	inputs[8] = subarray(radial, make_span(shell_subscripts));

	const auto sums = read_sums<double>(correlate(inputs, window));

	CHECK( sums == expected );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should reject operands of the wrong shape or "
	"precision, and a pixel size that is not positive",
	"[em_alignment]"
)
{
	const auto window = em::gridding_window::linear();
	const search_case data(8, 8, {{ 2, 1, 2, 2 }}, 59);
	const auto start = make_start(data, 4, 19);
	auto inputs =
		make_correlation_inputs<float>(data, { 2, 1, 2, 1 }, start);
	const auto accepted = correlate(inputs, window);
	CHECK( accepted.first.get_storage() != nullptr );

	SECTION( "accumulators that do not broadcast" )
	{
		inputs[0] = make_array<float>({ 3, 1, 2, 1, 5 }, {});
		inputs[1] = make_array<float>({ 3, 1, 2, 1, 5 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "accumulators without a sum per shell" )
	{
		inputs[0] = make_array<float>({ 2, 1, 2, 1, 4 }, {});
		inputs[1] = make_array<float>({ 2, 1, 2, 1, 4 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "images that are not half spectra" )
	{
		inputs[2] = make_complex_array<float>({ 2, 1, 1, 1, 8, 8 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "volumes that are not cubic" )
	{
		inputs[3] = make_complex_array<float>({ 8, 6, 5 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "transforms that are not 3x4" )
	{
		inputs[4] = make_array<float>({ 2, 1, 4, 4 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "shifts without two components" )
	{
		inputs[5] = make_array<float>({ 2, 3 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "CTF parameters without four components" )
	{
		inputs[6] = make_array<float>({ 2, 1, 1, 1, 3 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "weights that do not broadcast" )
	{
		inputs[7] = make_array<float>({ 2, 1, 2, 3 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "radial weights without a weight per shell" )
	{
		inputs[8] = make_array<float>({ 4 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "operands of another precision" )
	{
		inputs[7] = make_array<double>({ 2, 1, 2, 2 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "a pixel size of 0" )
	{
		CHECK_THROWS_AS(
			em::correlate_ctf_slices(
				inputs[0],
				inputs[1],
				inputs[2],
				inputs[3],
				inputs[4],
				inputs[5],
				inputs[6],
				inputs[7],
				inputs[8],
				window,
				make_optics(),
				0.0,
				context
			),
			std::invalid_argument
		);
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_slices_likelihood should score the slices of extract_slices as "
	"they are, and match_weighted_slices_likelihood times their spectrum "
	"weights",
	"[em_alignment]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const auto window = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(1.5, 6.0)
	);
	const auto h = n / 2 + 1;
	search_case data(n, 2 * n, {{ 2, 2, 2, 3 }}, 83);
	data.set_radial(make_cut_radial(n));
	auto spectra = read_spectra(data, window);

	SECTION( "as they are" )
	{
		spectra.set_transfer(std::vector<double>(2 * n * h, 1.0));
		const auto reference = compute_reference(data, spectra);

		// Outside the assertions, which a device without the operation
		// skips.
		const auto wide = read_real<double>(
			match_plain(make_inputs<double>(data), window)
		);
		const auto single = read_real<float>(
			match_plain(make_inputs<float>(data), window)
		);

		CHECK( measure_gap(wide, reference) < 1e-11 );
		CHECK( measure_gap(single, reference) < 1e-4 );
	}

	SECTION( "times spectrum weights" )
	{
		const auto weights = make_spectrum_weights(data, 85);
		spectra.set_transfer(weights);
		const auto reference = compute_reference(data, spectra);

		const auto wide = read_real<double>(
			match_weighted(
				make_inputs<double>(data),
				make_array<double>({ 2, 1, 1, 1, n, h }, weights),
				window
			)
		);
		const auto single = read_real<float>(
			match_weighted(
				make_inputs<float>(data),
				make_array<float>({ 2, 1, 1, 1, n, h }, weights),
				window
			)
		);

		CHECK( measure_gap(wide, reference) < 1e-11 );
		CHECK( measure_gap(single, reference) < 1e-4 );
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_slices should sum the slices of extract_slices as they are, "
	"and correlate_weighted_slices times their spectrum weights",
	"[em_alignment]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const auto h = n / 2 + 1;
	const auto window = em::gridding_window::linear();
	search_case data(n, 2 * n, {{ 2, 2, 2, 3 }}, 89);
	data.set_radial(make_cut_radial(n));
	auto spectra = read_spectra(data, window);

	// Sums for each hypothesis, and for each volume and transform.
	extent_list_type batch;
	std::array<bool, 4> kept{};
	std::tie(batch, kept) = GENERATE(
		table<extent_list_type, std::array<bool, 4>>({
			{ { 2, 2, 2, 3 }, {{ true, true, true, true }} },
			{ { 2, 2, 1 }, {{ false, true, true, false }} }
		})
	);
	const auto start = make_start(data, count_of(batch), 91);

	SECTION( "as they are" )
	{
		spectra.set_transfer(std::vector<double>(2 * n * h, 1.0));
		const auto expected = sum_terms(
			data, compute_shell_terms(data, spectra), kept, start
		);

		const auto wide = read_sums<double>(
			correlate_plain(
				make_correlation_inputs<double>(data, batch, start), window
			)
		);
		const auto single = read_sums<float>(
			correlate_plain(
				make_correlation_inputs<float>(data, batch, start), window
			)
		);

		CHECK( measure_shell_gap(wide, expected) < 1e-11 );
		CHECK( measure_shell_gap(single, expected) < 1e-4 );
	}

	SECTION( "times spectrum weights" )
	{
		const auto weights = make_spectrum_weights(data, 93);
		spectra.set_transfer(weights);
		const auto expected = sum_terms(
			data, compute_shell_terms(data, spectra), kept, start
		);

		const auto wide = read_sums<double>(
			correlate_weighted(
				make_correlation_inputs<double>(data, batch, start),
				make_array<double>({ 2, 1, 1, 1, n, h }, weights),
				window
			)
		);
		const auto single = read_sums<float>(
			correlate_weighted(
				make_correlation_inputs<float>(data, batch, start),
				make_array<float>({ 2, 1, 1, 1, n, h }, weights),
				window
			)
		);

		CHECK( measure_shell_gap(wide, expected) < 1e-11 );
		CHECK( measure_shell_gap(single, expected) < 1e-4 );
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_weighted_slices_likelihood and correlate_weighted_slices should "
	"give, with the images of ctf_2d, what match_ctf_slices_likelihood and "
	"correlate_ctf_slices give",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const auto window = em::gridding_window::linear();
	search_case data(n, 2 * n, {{ 2, 1, 3, 2 }}, 97);
	const auto spectra = read_spectra(data, window);
	const auto ctf = make_array<double>(
		{ 2, 1, 1, 1, n, h }, spectra.get_transfer()
	);

	SECTION( "a matching" )
	{
		const auto scores = match_case<double>(data, window);
		const auto weighted = read_real<double>(
			match_weighted(make_inputs<double>(data), ctf, window)
		);

		CHECK(
			measure_gap(
				weighted, { scores, compute_reference(data, spectra).second }
			) < 1e-11
		);
	}

	SECTION( "a correlation" )
	{
		const extent_list_type batch = { 2, 1, 1, 1 };
		const auto start = make_start(data, 2, 99);
		auto expected = sum_terms(
			data,
			compute_shell_terms(data, spectra),
			{{ true, false, false, false }},
			start
		);
		const auto sums = correlate_case<double>(data, batch, start, window);
		expected.get_cross() = sums.first;
		expected.get_power() = sums.second;

		const auto weighted = read_sums<double>(
			correlate_weighted(
				make_correlation_inputs<double>(data, batch, start),
				ctf,
				window
			)
		);

		CHECK( measure_shell_gap(weighted, expected) < 1e-11 );
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_weighted_slices_likelihood should read a view of the spectrum "
	"weights, shared by the images, up to the last shell that weighs",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const auto window = em::gridding_window::linear();
	search_case data(n, 2 * n, {{ 2, 1, 2, 2 }}, 101);
	data.set_radial(make_cut_radial(n));
	auto spectra = read_spectra(data, window);

	// The view takes every other row and column of the array. The last
	// shell of the radial weights is 0.
	const auto values = make_values(n * h, 103);
	std::vector<double> transfer(2 * n * h);
	std::vector<double> spread(
		2 * n * 2 * h, std::numeric_limits<double>::quiet_NaN()
	);
	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		const auto k_x = static_cast<std::ptrdiff_t>(column);
		const auto value = values[row * h + column];
		transfer[row * h + column] = value;
		transfer[(n + row) * h + column] = value;
		if (shell_of(k_x, frequency_of(row, n)) < n / 2)
		{
			spread[2 * row * 2 * h + 2 * column] = value;
		}
	}
	auto whole = make_array<double>({ 2 * n, 2 * h }, spread);
	const std::array<dynamic_subscript, 2> subscripts = {{
		slice(0, n, 2), slice(0, h, 2)
	}};
	spectra.set_transfer(transfer);

	const auto scores = read_real<double>(
		match_weighted(
			make_inputs<double>(data),
			subarray(whole, make_span(subscripts)),
			window
		)
	);

	CHECK( measure_gap(scores, compute_reference(data, spectra)) < 1e-11 );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_slices_likelihood and match_weighted_slices_likelihood should "
	"leave a score of minus infinity as it is, and read none of its operands",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const auto window = em::gridding_window::linear();
	search_case data(n, n, {{ 2, 2, 1, 2 }}, 107);
	auto spectra = read_spectra(data, window);
	auto scores = data.get_scores();
	for (const auto element : { 2, 3, 6, 7 })
	{
		// The hypotheses of the second volume.
		scores[static_cast<std::size_t>(element)] = minus_infinity;
	}
	data.set_scores(scores);
	data.poison_volume(1);
	const auto weights = make_spectrum_weights(data, 109);
	const auto weigh = GENERATE(false, true);
	spectra.set_transfer(
		weigh ? weights : std::vector<double>(2 * n * h, 1.0)
	);
	const auto reference = compute_reference(data, spectra);

	const auto inputs = make_inputs<double>(data);
	const auto result = read_real<double>(
		weigh
			? match_weighted(
				inputs,
				make_array<double>({ 2, 1, 1, 1, n, h }, weights),
				window
			)
			: match_plain(inputs, window)
	);

	REQUIRE( result.size() == scores.size() );
	for (std::size_t i = 0; i < result.size(); ++i)
	{
		INFO( "score " << i );
		if (scores[i] == minus_infinity)
		{
			CHECK( result[i] == minus_infinity );
		}
		else
		{
			CHECK(
				std::abs(result[i] - reference.first[i]) <
				1e-11 * (1.0 + reference.second[i])
			);
		}
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_slices_likelihood, match_weighted_slices_likelihood, "
	"correlate_slices and correlate_weighted_slices should update their "
	"accumulators in place",
	"[em_alignment]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const auto window = em::gridding_window::linear();
	const search_case data(n, 2 * n, {{ 2, 1, 2, 2 }}, 113);
	const auto weights = make_array<double>(
		{ 2, 1, 1, 1, n, h }, make_spectrum_weights(data, 115)
	);
	const auto weigh = GENERATE(false, true);

	SECTION( "scores" )
	{
		auto inputs = make_inputs<double>(data);
		const auto run = [&] (array *out)
		{
			return weigh
				? match_weighted(inputs, weights, window, out)
				: match_plain(inputs, window, out);
		};
		const auto expected = read_real<double>(run(nullptr));

		const auto result = run(&inputs[0]);

		CHECK( result.get_storage() == inputs[0].get_storage() );
		CHECK(
			measure_gap(
				read_real<double>(inputs[0]),
				{ expected, std::vector<double>(expected.size(), 0.0) }
			) < 1e-10
		);
	}

	SECTION( "sums" )
	{
		const extent_list_type batch = { 2, 1, 1, 1 };
		auto inputs = make_correlation_inputs<double>(
			data, batch, make_start(data, 2, 117)
		);
		const auto run = [&] (array *cross_out, array *power_out)
		{
			return weigh
				? correlate_weighted(
					inputs, weights, window, cross_out, power_out
				)
				: correlate_plain(inputs, window, cross_out, power_out);
		};
		const auto expected = read_sums<double>(run(nullptr, nullptr));

		const auto result = run(&inputs[0], &inputs[1]);

		CHECK( result.first.get_storage() == inputs[0].get_storage() );
		CHECK( result.second.get_storage() == inputs[1].get_storage() );
		shell_sum_table reference(2, h);
		reference.get_cross() = expected.first;
		reference.get_power() = expected.second;
		CHECK(
			measure_shell_gap(read_sums<double>(result), reference) < 1e-10
		);
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_weighted_slices_likelihood and correlate_weighted_slices should "
	"reject spectrum weights of the wrong shape or type",
	"[em_alignment]"
)
{
	const auto window = em::gridding_window::linear();
	const search_case data(8, 8, {{ 2, 1, 2, 2 }}, 119);
	const auto matching = make_inputs<float>(data);
	const auto correlation = make_correlation_inputs<float>(
		data, { 2, 1, 1, 1 }, make_start(data, 2, 121)
	);
	const auto reject = [&] (const array &weights)
	{
		CHECK_THROWS_AS(
			match_weighted(matching, weights, window), std::invalid_argument
		);
		CHECK_THROWS_AS(
			correlate_weighted(correlation, weights, window),
			std::invalid_argument
		);
	};

	reject(make_array<float>({ 8, 8 }, {}));
	reject(make_array<float>({ 5 }, {}));
	reject(make_array<float>({ 3, 1, 1, 1, 8, 5 }, {}));
	reject(make_array<double>({ 8, 5 }, {}));
	reject(make_complex_array<float>({ 8, 5 }, {}));
}
