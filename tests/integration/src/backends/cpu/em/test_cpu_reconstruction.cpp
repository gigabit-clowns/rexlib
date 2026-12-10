// SPDX-License-Identifier: GPL-3.0-only

// The reconstruction cases that compare bits, which only the CPU promises:
// the order of its sums is the same for every split of the work.

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "em/fixtures/reconstruction_fixture.hpp"

#include <rexlib/em/functional/reconstruction.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/functional/spectrum.hpp>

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
	"insert_slices should give the same bits for a batch split across calls "
	"into the same accumulators",
	"[em_reconstruction][cpu]"
)
{
	const std::size_t n = 12;
	const std::size_t big = 24;
	const std::size_t count = 40;
	const auto h = n / 2 + 1;
	const extent_list_type volume = { big, big, big / 2 + 1 };

	std::mt19937 engine(15);
	std::uniform_real_distribution<float> unit(-1.0f, 1.0f);
	std::vector<float> images(count * n * n);
	for (auto &value : images)
	{
		value = unit(engine);
	}
	std::vector<float> transforms;
	for (std::size_t b = 0; b < count; ++b)
	{
		for (const auto value : make_transform(random_rotation(engine), 0, 0))
		{
			transforms.push_back(static_cast<float>(value));
		}
	}
	const auto slices =
		rfft2(make_array(context, { count, n, n }, images), context);
	const auto all_transforms =
		make_array(context, { count, 3, 4 }, transforms);
	const auto radial =
		make_array(context, { h }, std::vector<float>(h, 1.0f));
	const auto window = em::gridding_window::linear();

	const auto make_accumulators = [&]()
	{
		return std::make_pair(
			zeros(
				make_descriptor(volume, numerical_type::complex_float32),
				memory_resource_affinity::device,
				context
			),
			zeros(
				make_descriptor(volume, numerical_type::float32),
				memory_resource_affinity::device,
				context
			)
		);
	};

	auto whole = make_accumulators();
	em::insert_slices(
		whole.first,
		whole.second,
		slices,
		all_transforms,
		make_zero_shift<float>(context),
		make_unit_weight<float>(context),
		radial,
		window,
		context,
		&whole.first,
		&whole.second
	);

	auto split = make_accumulators();
	const auto slice_values = read_array<std::complex<float>>(context, slices);
	const auto half = count / 2;
	for (std::size_t part = 0; part < 2; ++part)
	{
		const std::vector<std::complex<float>> part_slices(
			slice_values.begin() + part * half * n * h,
			slice_values.begin() + (part + 1) * half * n * h
		);
		const std::vector<float> part_transforms(
			transforms.begin() + part * half * 12,
			transforms.begin() + (part + 1) * half * 12
		);
		em::insert_slices(
			split.first,
			split.second,
			make_array(context, { half, n, h }, part_slices),
			make_array(context, { half, 3, 4 }, part_transforms),
			make_zero_shift<float>(context),
			make_unit_weight<float>(context),
			radial,
			window,
			context,
			&split.first,
			&split.second
		);
	}

	CHECK(
		read_array<std::complex<float>>(context, split.first) ==
		read_array<std::complex<float>>(context, whole.first)
	);
	CHECK(
		read_array<float>(context, split.second) ==
		read_array<float>(context, whole.second)
	);
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"insert_slices should give every element of accumulators that repeat "
	"one volume the bits of its own call",
	"[em_reconstruction][cpu]"
)
{
	const std::size_t n = 8;
	const std::size_t big = 12;
	const std::size_t count = 2;
	const auto h = n / 2 + 1;
	const extent_list_type volume = { big, big, big / 2 + 1 };
	const extent_list_type repeated = { count, big, big, big / 2 + 1 };
	const auto voxel_count = count_of(volume);

	std::mt19937 engine(23);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	std::vector<complex_type> numerator_values(voxel_count);
	std::vector<double> denominator_values(voxel_count);
	for (std::size_t i = 0; i < voxel_count; ++i)
	{
		numerator_values[i] = complex_type(unit(engine), unit(engine));
		denominator_values[i] = unit(engine);
	}
	std::vector<double> images(count * n * n);
	for (auto &value : images)
	{
		value = unit(engine);
	}
	std::vector<double> transforms;
	for (std::size_t b = 0; b < count; ++b)
	{
		for (const auto value : make_transform(random_rotation(engine), 0, 0))
		{
			transforms.push_back(value);
		}
	}

	const auto numerator = make_array(context, volume, numerator_values);
	const auto denominator = make_array(context, volume, denominator_values);
	const auto slices =
		rfft2(make_array(context, { count, n, n }, images), context);
	const auto radial =
		make_array(context, { h }, std::vector<double>(h, 1.0));
	const auto window = em::gridding_window::linear();

	const auto together = em::insert_slices(
		broadcast_to(numerator, make_span(repeated)),
		broadcast_to(denominator, make_span(repeated)),
		slices,
		make_array(context, { count, 3, 4 }, transforms),
		make_zero_shift<double>(context),
		make_unit_weight<double>(context),
		radial,
		window,
		context
	);
	const auto together_numerator =
		read_array<complex_type>(context, together.first);
	const auto together_denominator =
		read_array<double>(context, together.second);
	REQUIRE( together_numerator.size() == count * voxel_count );
	REQUIRE( together_denominator.size() == count * voxel_count );

	const auto slice_values = read_array<complex_type>(context, slices);
	for (std::size_t b = 0; b < count; ++b)
	{
		INFO( "element " << b );
		const std::vector<complex_type> own_slice(
			slice_values.begin() + b * n * h,
			slice_values.begin() + (b + 1) * n * h
		);
		const std::vector<double> own_transform(
			transforms.begin() + b * 12,
			transforms.begin() + (b + 1) * 12
		);
		const auto alone = em::insert_slices(
			numerator,
			denominator,
			make_array(context, { n, h }, own_slice),
			make_array(context, { 3, 4 }, own_transform),
			make_zero_shift<double>(context),
			make_unit_weight<double>(context),
			radial,
			window,
			context
		);
		const auto alone_numerator =
			read_array<complex_type>(context, alone.first);
		const auto alone_denominator =
			read_array<double>(context, alone.second);

		CHECK(
			std::equal(
				alone_numerator.begin(),
				alone_numerator.end(),
				together_numerator.begin() + b * voxel_count
			)
		);
		CHECK(
			std::equal(
				alone_denominator.begin(),
				alone_denominator.end(),
				together_denominator.begin() + b * voxel_count
			)
		);
	}
}

TEST_CASE_METHOD(
	hypothesis_fixture,
	"the insertions should not read an image whose weights are all 0, and "
	"should give the other hypotheses the bits of the call without it",
	"[em_reconstruction][cpu]"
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

	CHECK( have_same_bits(result, expected) );
}

TEST_CASE_METHOD(
	hypothesis_fixture,
	"insert_slices should not read a slice whose weight is 0 when every "
	"transform has one slice, and should give the others the bits of the "
	"call without it",
	"[em_reconstruction][cpu]"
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

	CHECK( have_same_bits(result, expected) );
}

TEST_CASE_METHOD(
	hypothesis_fixture,
	"the insertions should give the same bits in place, and for a table "
	"split along its transforms across calls",
	"[em_reconstruction][cpu]"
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
		have_same_bits(read_accumulators<float>(inputs[0], inputs[1]), whole)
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
	CHECK( have_same_bits(split, whole) );
}
