// SPDX-License-Identifier: GPL-3.0-only

// The alignment cases that compare bits, which only the CPU promises:
// the order of its sums is the same for every split of the work.

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "em/fixtures/alignment_fixture.hpp"

#include <rexlib/em/functional/alignment.hpp>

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
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::test::alignment_cases;

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices_likelihood should leave a score of minus infinity as it "
	"is, read none of its operands, and give the other scores the bits they "
	"have without it",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const count_list_type counts = {{ 2, 2, 2, 3 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 23);
	const auto unmasked = match_case<float>(data, window);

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

	REQUIRE( scores.size() == unmasked.size() );
	for (std::size_t element = 0; element < scores.size(); ++element)
	{
		INFO( "score " << element );
		if (masked[element])
		{
			CHECK( scores[element] == minus_infinity );
		}
		else
		{
			CHECK( scores[element] == unmasked[element] );
		}
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices_likelihood should give every score of a batch the bits "
	"of its own call, into the output it is given and in place",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const count_list_type counts = {{ 2, 2, 2, 2 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, 12, counts, 43);
	data.set_radial(make_cut_radial(n));
	auto inputs = make_inputs<float>(data);

	auto out = empty(
		make_descriptor(
			{ counts[0], counts[1], counts[2], counts[3] },
			numerical_type::float32
		),
		memory_resource_affinity::device,
		context
	);
	const auto batch = match(inputs, window, &out);
	REQUIRE( batch.get_storage() == out.get_storage() );
	const auto scores = read_real<float>(batch);

	std::size_t element = 0;
	for (std::size_t i = 0; i < counts[0]; ++i)
	for (std::size_t k = 0; k < counts[1]; ++k)
	for (std::size_t r = 0; r < counts[2]; ++r)
	for (std::size_t s = 0; s < counts[3]; ++s)
	{
		const auto at = [] (std::size_t position)
		{
			return dynamic_subscript(static_cast<std::ptrdiff_t>(position));
		};
		const std::array<dynamic_subscript, 4> score_subscripts = {{
			at(i), at(k), at(r), at(s)
		}};
		const std::array<dynamic_subscript, 2> first_subscripts = {{
			at(i), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 2> volume_subscripts = {{
			at(k), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 2> transform_subscripts = {{
			at(r), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 2> shift_subscripts = {{
			at(s), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 1> every_subscript = {{
			dynamic_subscript(ellipsis())
		}};
		std::vector<array> single;
		single.push_back(subarray(inputs[0], make_span(score_subscripts)));
		single.push_back(subarray(inputs[1], make_span(first_subscripts)));
		single.push_back(subarray(inputs[2], make_span(volume_subscripts)));
		single.push_back(subarray(inputs[3], make_span(transform_subscripts)));
		single.push_back(subarray(inputs[4], make_span(shift_subscripts)));
		single.push_back(subarray(inputs[5], make_span(first_subscripts)));
		single.push_back(subarray(inputs[6], make_span(every_subscript)));

		const auto score = read_real<float>(match(single, window));

		INFO( "score " << element );
		REQUIRE( score.size() == 1 );
		CHECK( score[0] == scores[element] );
		++element;
	}

	const auto in_place = match(inputs, window, &inputs[0]);
	REQUIRE( in_place.get_storage() == inputs[0].get_storage() );
	CHECK( read_real<float>(in_place) == scores );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should give the hypotheses whose weight is not 0 "
	"the bits they have without the others",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 2, 2, 2, 3 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 71);
	const search_case unmasked = data;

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

	const extent_list_type batch = {
		counts[0], counts[1], counts[2], counts[3]
	};
	const auto start = make_start(data, data.get_score_count(), 3);
	const auto plain =
		correlate_case<float>(unmasked, batch, start, window);

	const auto sums = correlate_case<float>(data, batch, start, window);

	REQUIRE( sums.first.size() == plain.first.size() );
	for (std::size_t place = 0; place < sums.first.size(); ++place)
	{
		INFO( "element " << place / h << ", shell " << place % h );
		if (masked[place / h])
		{
			CHECK( sums.first[place] == start.first[place] );
			CHECK( sums.second[place] == start.second[place] );
		}
		else
		{
			CHECK( sums.first[place] == plain.first[place] );
			CHECK( sums.second[place] == plain.second[place] );
		}
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should give the bits of a call without outputs "
	"into the outputs it is given and in place",
	"[em_alignment][cpu]"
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
	auto inputs = make_correlation_inputs<float>(data, batch, start);
	const auto expected = read_sums<float>(correlate(inputs, window));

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
	CHECK( read_sums<float>(given) == expected );
	CHECK( read_real<float>(inputs[0]) == start.first );

	const auto in_place = correlate(inputs, window, &inputs[0], &inputs[1]);

	REQUIRE( in_place.first.get_storage() == inputs[0].get_storage() );
	REQUIRE( in_place.second.get_storage() == inputs[1].get_storage() );
	CHECK( read_sums<float>(in_place) == expected );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should give the sums of every element of a batch "
	"the bits of their own call",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 2, 2, 2, 2 }};
	const extent_list_type batch = {
		counts[0], counts[1], counts[2], counts[3]
	};
	const auto window = em::gridding_window::linear();
	search_case data(n, 12, counts, 83);
	data.set_radial(make_cut_radial(n));
	const auto start = make_start(data, data.get_score_count(), 15);
	auto inputs = make_correlation_inputs<float>(data, batch, start);
	const auto sums = read_sums<float>(correlate(inputs, window));

	std::size_t element = 0;
	for (std::size_t i = 0; i < counts[0]; ++i)
	for (std::size_t k = 0; k < counts[1]; ++k)
	for (std::size_t r = 0; r < counts[2]; ++r)
	for (std::size_t s = 0; s < counts[3]; ++s)
	{
		const auto at = [] (std::size_t position)
		{
			return dynamic_subscript(static_cast<std::ptrdiff_t>(position));
		};
		const std::array<dynamic_subscript, 5> sum_subscripts = {{
			at(i), at(k), at(r), at(s), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 4> weight_subscripts = {{
			at(i), at(k), at(r), at(s)
		}};
		const std::array<dynamic_subscript, 2> first_subscripts = {{
			at(i), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 2> volume_subscripts = {{
			at(k), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 2> transform_subscripts = {{
			at(r), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 2> shift_subscripts = {{
			at(s), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 1> every_subscript = {{
			dynamic_subscript(ellipsis())
		}};
		std::vector<array> single;
		single.push_back(subarray(inputs[0], make_span(sum_subscripts)));
		single.push_back(subarray(inputs[1], make_span(sum_subscripts)));
		single.push_back(subarray(inputs[2], make_span(first_subscripts)));
		single.push_back(subarray(inputs[3], make_span(volume_subscripts)));
		single.push_back(subarray(inputs[4], make_span(transform_subscripts)));
		single.push_back(subarray(inputs[5], make_span(shift_subscripts)));
		single.push_back(subarray(inputs[6], make_span(first_subscripts)));
		single.push_back(subarray(inputs[7], make_span(weight_subscripts)));
		single.push_back(subarray(inputs[8], make_span(every_subscript)));

		const auto own = read_sums<float>(correlate(single, window));

		INFO( "element " << element );
		REQUIRE( own.first.size() == h );
		for (std::size_t shell = 0; shell < h; ++shell)
		{
			CHECK( own.first[shell] == sums.first[element * h + shell] );
			CHECK( own.second[shell] == sums.second[element * h + shell] );
		}
		++element;
	}
}
