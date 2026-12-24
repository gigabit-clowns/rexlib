// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_matching_task.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_likelihood_statistic.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/dispatch/slice_matching_layout_plan.hpp>
#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>
#include <backends/cpu/em/skeletons/central_slice/ctf_transfer.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_extractor.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_operand_cores.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_matching_tuning.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_shell_statistic.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include "fixtures/slice_correlation_operands.hpp"
#include "fixtures/slice_matching_operands.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numeric>
#include <tuple>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

/**
 * @brief What the cross sums and the power sums of a correlating task
 * start with.
 *
 * @param count The number of sums of each kind.
 */
std::pair<std::vector<double>, std::vector<double>> make_start_sums(
	std::size_t count
)
{
	std::pair<std::vector<double>, std::vector<double>> result;
	for (std::size_t i = 0; i < count; ++i)
	{
		result.first.push_back(0.5 + static_cast<double>(i));
		result.second.push_back(-0.25 * static_cast<double>(i + 1));
	}
	return result;
}

/**
 * @brief Run one correlating task over the kept slices of a tilt case,
 * with a weight for every tilt image of every particle.
 *
 * The accumulators have the batch of the scores of the case and start
 * with make_start_sums.
 *
 * @param weights The weights, laid out (particle, tilt).
 * @return The cross sums and the power sums.
 */
std::pair<std::vector<double>, std::vector<double>> run_weighted_task(
	const matching_case<double> &data,
	const em::gridding_window &gridding,
	const std::vector<double> &weights,
	const slice_matching_tuning &tuning,
	const loop_schedule &inner
)
{
	using statistic_type = slice_shell_statistic;

	const auto n = data.get_slice_extent();
	const auto matching = make_matching_descriptors(data);
	auto sum_extents = data.get_batch(0);
	sum_extents.push_back(n / 2 + 1);
	const auto sums = make_descriptor<double>(sum_extents, false);
	const std::array<operand_descriptor, 2> outputs = {{ sums, sums }};
	const std::array<operand_descriptor, 9> inputs = {{
		sums,
		sums,
		matching[1],
		matching[2],
		matching[3],
		matching[4],
		matching[5],
		make_descriptor<double>({ 2, 3, 1, 1 }, false),
		matching[6]
	}};
	const auto plan =
		make_correlation_plan(make_span(outputs), make_span(inputs));

	const slice_extractor<double> extractor(
		gridding,
		make_matched_slice_core(n),
		get_input_core(plan, statistic_type::volume_index),
		get_input_core(plan, statistic_type::transform_index)
	);
	const auto volumes = prepare_matched_volumes(data, extractor);
	const slice_disc call_disc(n, widest_shell_of(data));
	const auto transfers = ctf_transfer::make_table(
		make_ctf_phase_coefficients(make_optics(), case_pixel_size, n),
		get_input_core(plan, statistic_type::transfer_index),
		plan.get_input_layout(statistic_type::transfer_index),
		data.get_parameters().data(),
		call_disc,
		slice_matching_tuning(),
		loop_schedule()
	);

	const auto count = data.get_scores().size() * (n / 2 + 1);
	const auto start = make_start_sums(count);
	std::pair<std::vector<double>, std::vector<double>> result(
		std::vector<double>(count, -7.0), std::vector<double>(count, -7.0)
	);
	const auto operands = std::make_tuple(
		start.first.data(),
		start.second.data(),
		data.get_images().data(),
		data.get_volumes().data(),
		data.get_transforms().data(),
		data.get_shifts().data(),
		data.get_parameters().data(),
		weights.data(),
		data.get_radial().data()
	);
	slice_matching_task<double, ctf_transfer, statistic_type> task(
		plan, extractor, *volumes, call_disc, transfers, tuning, inner
	);
	const auto kept_count =
		plan.get_kept_slice_layout().compute_element_count();
	for (std::size_t kept = 0; kept < kept_count; ++kept)
	{
		task.run(
			kept,
			std::make_tuple(result.first.data(), result.second.data()),
			operands
		);
	}
	return result;
}

/**
 * @brief Run one correlating task on the calling thread, with the tuning
 * of the programs.
 */
std::pair<std::vector<double>, std::vector<double>> run_weighted_task(
	const matching_case<double> &data,
	const em::gridding_window &gridding,
	const std::vector<double> &weights
)
{
	return run_weighted_task(
		data, gridding, weights, slice_matching_tuning(), loop_schedule()
	);
}

/**
 * @brief Run one task over kept slices of a case.
 *
 * @param last_shell The last shell of the disc of the call.
 * @param order The kept slices to run, in the order to run them.
 * @param tuning The tuning of the task.
 * @param inner The threads the task spreads the inside of a run over.
 * @return std::vector<T> The scores.
 */
template <typename T>
std::vector<T> run_task(
	const matching_case<T> &data,
	const em::gridding_window &gridding,
	std::ptrdiff_t last_shell,
	const std::vector<std::size_t> &order,
	const slice_matching_tuning &tuning,
	const loop_schedule &inner
)
{
	const auto plan = make_matching_plan(data);
	const auto n = data.get_slice_extent();
	const slice_extractor<T> extractor(
		gridding,
		make_matched_slice_core(n),
		get_input_core(plan, slice_likelihood_statistic::volume_index),
		get_input_core(plan, slice_likelihood_statistic::transform_index)
	);
	const auto volumes = prepare_matched_volumes(data, extractor);
	const slice_disc call_disc(n, last_shell);
	const auto transfers = ctf_transfer::make_table(
		make_ctf_phase_coefficients(make_optics(), case_pixel_size, n),
		get_input_core(plan, slice_likelihood_statistic::transfer_index),
		plan.get_input_layout(slice_likelihood_statistic::transfer_index),
		data.get_parameters().data(),
		call_disc,
		slice_matching_tuning(),
		loop_schedule()
	);

	std::vector<T> result(data.get_scores().size(), T(-7));
	const auto operands = std::make_tuple(
		data.get_scores().data(),
		data.get_images().data(),
		data.get_volumes().data(),
		data.get_transforms().data(),
		data.get_shifts().data(),
		data.get_parameters().data(),
		data.get_radial().data()
	);
	slice_matching_task<T, ctf_transfer, slice_likelihood_statistic> task(
		plan, extractor, *volumes, call_disc, transfers, tuning, inner
	);
	for (const auto kept : order)
	{
		task.run(kept, std::make_tuple(result.data()), operands);
	}
	return result;
}

/**
 * @brief Run one task over every kept slice of a case, in their order.
 */
template <typename T>
std::vector<T> run_task(
	const matching_case<T> &data,
	const em::gridding_window &gridding,
	std::ptrdiff_t last_shell,
	const slice_matching_tuning &tuning,
	const loop_schedule &inner
)
{
	const auto plan = make_matching_plan(data);
	std::vector<std::size_t> order(
		plan.get_kept_slice_layout().compute_element_count()
	);
	std::iota(order.begin(), order.end(), std::size_t(0));
	return run_task(data, gridding, last_shell, order, tuning, inner);
}

/**
 * @brief Run one task over every kept slice of a case, in their order,
 * with the tuning of the programs.
 */
template <typename T>
std::vector<T> run_task(
	const matching_case<T> &data,
	const em::gridding_window &gridding,
	std::ptrdiff_t last_shell,
	const loop_schedule &inner
)
{
	return run_task(
		data, gridding, last_shell, slice_matching_tuning(), inner
	);
}

/**
 * @brief Run one task over every kept slice of a case on the calling
 * thread.
 */
template <typename T>
std::vector<T> run_task(
	const matching_case<T> &data,
	const em::gridding_window &gridding
)
{
	return run_task(data, gridding, widest_shell_of(data), loop_schedule());
}

} // anonymous namespace

TEST_CASE(
	"slice_matching_task should add to each score the matches reduced into "
	"it",
	"[slice_matching_task]"
)
{
	const auto n = GENERATE(std::size_t(6), std::size_t(7));
	const auto gridding = em::gridding_window::linear();
	INFO( "n = " << n );

	SECTION( "over reduced volumes" )
	{
		const auto data = make_search_case<double>(n, 2 * n, 31);

		check_scores_close(
			run_task(data, gridding),
			reference_scores(data, gridding),
			1e-10
		);
	}

	SECTION( "with shifts and radial weights of each image" )
	{
		const auto data = make_local_case<double>(n, 2 * n, 32);

		check_scores_close(
			run_task(data, gridding),
			reference_scores(data, gridding),
			1e-10
		);
	}

	SECTION( "over reduced tilts with a transform each" )
	{
		const auto data = make_tilt_case<double>(n, 2 * n, 33);

		check_scores_close(
			run_task(data, gridding),
			reference_scores(data, gridding),
			1e-10
		);
	}
}

TEST_CASE(
	"slice_matching_task should match in single precision",
	"[slice_matching_task]"
)
{
	const auto data = make_search_case<float>(6, 12, 34);
	const auto gridding = em::gridding_window::kaiser_bessel(1.5, 6.0);

	check_scores_close(
		run_task(data, gridding),
		reference_scores(data, gridding),
		1e-4
	);
}

TEST_CASE(
	"slice_matching_task should leave a score of minus infinity as it is "
	"and not match for it",
	"[slice_matching_task]"
)
{
	const auto minus_infinity = -std::numeric_limits<double>::infinity();
	const auto not_a_number = std::numeric_limits<double>::quiet_NaN();
	const auto gridding = em::gridding_window::linear();
	auto data = make_search_case<double>(6, 12, 35);
	auto &scores = data.get_scores();

	SECTION( "under a shift" )
	{
		// The scores are laid out (image, 1, transform, shift).
		scores[1] = minus_infinity;
		scores[9 + 2 * 3] = minus_infinity;

		const auto result = run_task(data, gridding);

		CHECK( result[1] == minus_infinity );
		CHECK( result[9 + 2 * 3] == minus_infinity );
		check_scores_close(result, reference_scores(data, gridding), 1e-10);
	}

	SECTION( "under an image whose samples are NaN" )
	{
		std::fill(scores.begin(), scores.begin() + 9, minus_infinity);
		auto &images = data.get_images();
		std::fill(
			images.begin(),
			images.begin() + 6 * 4,
			std::complex<double>(not_a_number, not_a_number)
		);

		const auto result = run_task(data, gridding);

		for (std::size_t i = 0; i < 9; ++i)
		{
			CHECK( result[i] == minus_infinity );
		}
		check_scores_close(result, reference_scores(data, gridding), 1e-10);
	}

	SECTION( "under every hypothesis of a kept slice" )
	{
		// The transform 1 is the kept slice 1.
		for (std::size_t image = 0; image < 2; ++image)
		{
			for (std::size_t shift = 0; shift < 3; ++shift)
			{
				scores[image * 9 + 3 + shift] = minus_infinity;
			}
		}

		const auto result = run_task(data, gridding);

		for (std::size_t image = 0; image < 2; ++image)
		{
			for (std::size_t shift = 0; shift < 3; ++shift)
			{
				CHECK( result[image * 9 + 3 + shift] == minus_infinity );
			}
		}
		check_scores_close(result, reference_scores(data, gridding), 1e-10);
	}
}

TEST_CASE(
	"slice_matching_task should match for scores that are NaN or plus "
	"infinity",
	"[slice_matching_task]"
)
{
	const auto gridding = em::gridding_window::linear();
	auto data = make_search_case<double>(6, 12, 36);
	data.get_scores()[2] = std::numeric_limits<double>::quiet_NaN();
	data.get_scores()[5] = std::numeric_limits<double>::infinity();

	const auto result = run_task(data, gridding);

	CHECK( std::isnan(result[2]) );
	CHECK( result[5] == std::numeric_limits<double>::infinity() );
	check_scores_close(result, reference_scores(data, gridding), 1e-10);
}

TEST_CASE(
	"slice_matching_task should copy the scores when the disc is empty",
	"[slice_matching_task]"
)
{
	auto data = make_search_case<float>(6, 12, 37);
	std::fill(data.get_radial().begin(), data.get_radial().end(), 0.0f);
	data.get_scores()[4] = -std::numeric_limits<float>::infinity();

	const auto result = run_task(
		data, em::gridding_window::linear(), -1, loop_schedule()
	);

	CHECK( identical_scores(result, data.get_scores()) );
}

TEST_CASE(
	"slice_matching_task should give the same scores to a kept slice "
	"whatever it ran before",
	"[slice_matching_task]"
)
{
	const auto gridding = em::gridding_window::linear();
	const auto data = make_local_case<float>(7, 14, 38);

	const auto result = run_task(
		data,
		gridding,
		widest_shell_of(data),
		{ 2, 0, 2, 1, 0 },
		slice_matching_tuning(),
		loop_schedule()
	);

	CHECK( identical_scores(result, run_task(data, gridding)) );
}

TEST_CASE(
	"slice_matching_task should give the same scores whatever threads its "
	"inside is spread over",
	"[slice_matching_task]"
)
{
	const auto gridding = em::gridding_window::linear();
	const auto thread_count = GENERATE(std::size_t(2), std::size_t(5));
	thread_pool threads(thread_count);
	const loop_schedule inner(threads, 1);

	SECTION( "with a score per image" )
	{
		auto data = make_local_case<float>(8, 16, 39);
		data.get_scores()[7] = -std::numeric_limits<float>::infinity();

		const auto result = run_task(
			data, gridding, widest_shell_of(data), inner
		);

		CHECK( identical_scores(result, run_task(data, gridding)) );
	}

	SECTION( "over reduced volumes, with a score per image" )
	{
		const auto data = make_search_case<float>(7, 14, 40);

		const auto result = run_task(
			data, gridding, widest_shell_of(data), inner
		);

		CHECK( identical_scores(result, run_task(data, gridding)) );
	}

	SECTION( "with images that add to one score" )
	{
		// The batch axes are (transform, image, shift), the images summed.
		const matching_case<float> data(
			8,
			16,
			{{
				{ 3, 1, 2 },
				{ 4, 1 },
				{},
				{ 3, 1, 1 },
				{ 2 },
				{ 4, 1 },
				{}
			}},
			47
		);

		const auto result = run_task(
			data, gridding, widest_shell_of(data), inner
		);

		CHECK( identical_scores(result, run_task(data, gridding)) );
	}
}

TEST_CASE(
	"slice_matching_task should give the same scores whatever threads and "
	"tuning spread its reduced slices",
	"[slice_matching_task]"
)
{
	const auto gridding = em::gridding_window::linear();
	const auto thread_count = GENERATE(std::size_t(2), std::size_t(5));
	const auto tuning = GENERATE(
		slice_matching_tuning(1, 1, 1),
		slice_matching_tuning(std::size_t(1) << 30, std::size_t(1) << 30, 1),
		slice_matching_tuning(std::size_t(1) << 30, 3 * sizeof(double), 8),
		slice_matching_tuning()
	);
	thread_pool threads(thread_count);
	const loop_schedule inner(threads, 1);
	INFO(
		thread_count << " threads, a sum budget of " <<
		tuning.get_sum_byte_budget() << " bytes, " <<
		tuning.get_slices_per_thread() << " slices per thread"
	);

	SECTION( "three tilts into the scores of each orientation" )
	{
		const auto data = make_tilt_case<float>(7, 14, 93);

		const auto result = run_task(
			data, gridding, widest_shell_of(data), tuning, inner
		);

		CHECK( identical_scores(result, run_task(data, gridding)) );
	}

	SECTION( "twelve slices into one score" )
	{
		// The batch axes are (particle, tilt, orientation, shift), all of
		// them summed.
		const matching_case<float> data(
			6,
			12,
			{{
				{},
				{ 2, 3, 1, 1 },
				{},
				{ 2, 3, 2, 1 },
				{ 2 },
				{ 2, 3, 1, 1 },
				{}
			}},
			94
		);

		const auto result = run_task(
			data, gridding, widest_shell_of(data), tuning, inner
		);

		CHECK( identical_scores(result, run_task(data, gridding)) );
		check_scores_close(result, reference_scores(data, gridding), 1e-4);
	}

	SECTION( "tilts with and without a weight into shell sums" )
	{
		const auto data = make_tilt_case<double>(6, 12, 95);
		const std::vector<double> weights = { 0.5, 0, 2, 0, 0, -1 };

		const auto result =
			run_weighted_task(data, gridding, weights, tuning, inner);

		CHECK( result == run_weighted_task(data, gridding, weights) );
	}
}

TEST_CASE(
	"slice_matching_task should add the reduced slices that have a "
	"hypothesis to correlate, and not read the images of the others",
	"[slice_matching_task]"
)
{
	const auto not_a_number = std::numeric_limits<double>::quiet_NaN();
	const auto gridding = em::gridding_window::linear();
	const std::size_t n = 6;
	const auto h = n / 2 + 1;
	auto data = make_tilt_case<double>(n, 2 * n, 91);
	const auto weighted_count =
		static_cast<std::size_t>(widest_shell_of(data) + 1);
	const auto every = run_weighted_task(
		data, gridding, { 1, 1, 1, 1, 1, 1 }
	);
	const auto without_second = run_weighted_task(
		data, gridding, { 1, 0, 1, 1, 1, 1 }
	);

	// The second tilt image of the first particle.
	const auto image_size = n * h;
	auto &images = data.get_images();
	std::fill_n(
		images.begin() + image_size,
		image_size,
		std::complex<double>(not_a_number, not_a_number)
	);
	const auto only_second = run_weighted_task(
		data, gridding, { 0, 1, 0, 1, 1, 1 }
	);
	const auto skipped = run_weighted_task(
		data, gridding, { 1, 0, 1, 1, 1, 1 }
	);

	CHECK( skipped == without_second );
	// The sums are laid out (particle, orientation, shift, shell), 4
	// elements per particle.
	REQUIRE( weighted_count > 0 );
	for (std::size_t element = 0; element < 4; ++element)
	{
		for (std::size_t shell = 0; shell < weighted_count; ++shell)
		{
			const auto i = element * h + shell;
			INFO( "element " << element << ", shell " << shell );
			CHECK( std::isnan(only_second.first[i]) );
			CHECK( skipped.first[i] != every.first[i] );
			CHECK( skipped.second[i] != every.second[i] );
		}
	}
	for (std::size_t i = 4 * h; i < every.first.size(); ++i)
	{
		CHECK( skipped.first[i] == every.first[i] );
		CHECK( skipped.second[i] == every.second[i] );
		CHECK( only_second.first[i] == every.first[i] );
		CHECK( only_second.second[i] == every.second[i] );
	}
}

TEST_CASE(
	"slice_matching_task should copy the accumulators of a kept slice "
	"whose every hypothesis is skipped",
	"[slice_matching_task]"
)
{
	const std::size_t n = 6;
	const auto h = n / 2 + 1;
	const auto data = make_tilt_case<double>(n, 2 * n, 92);
	const auto weighted_count =
		static_cast<std::size_t>(widest_shell_of(data) + 1);
	const auto sums = run_weighted_task(
		data, em::gridding_window::linear(), { 0, 0, 0, 1, 1, 1 }
	);

	const auto start = make_start_sums(sums.first.size());
	REQUIRE( weighted_count > 0 );
	for (std::size_t i = 0; i < 4 * h; ++i)
	{
		CHECK( sums.first[i] == start.first[i] );
		CHECK( sums.second[i] == start.second[i] );
	}
	for (std::size_t element = 4; element < 8; ++element)
	{
		for (std::size_t shell = 0; shell < weighted_count; ++shell)
		{
			const auto i = element * h + shell;
			INFO( "element " << element << ", shell " << shell );
			CHECK( sums.first[i] != start.first[i] );
			CHECK( sums.second[i] != start.second[i] );
		}
	}
}
