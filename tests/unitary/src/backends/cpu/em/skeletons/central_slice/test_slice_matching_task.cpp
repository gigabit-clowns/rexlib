// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_matching_task.hpp>

#include <backends/cpu/em/parameters/ctf_optics/ctf_phase_coefficients.hpp>
#include <backends/cpu/em/skeletons/central_slice/ctf_transfer.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_extractor.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_layout_plan.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_matching_tuning.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_score_statistic.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_score_tally.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/platform/constexpr.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include "fixtures/slice_matching_operands.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numeric>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

/**
 * @brief A statistic that scores as slice_score_statistic does and reads
 * the marks of the hypotheses from an input of their own, after the radial
 * weights. A mark of 0 skips a hypothesis.
 */
class marked_score_statistic
{
public:
	template <typename T>
	using tally_type = slice_score_tally<T>;

	static REXLIB_CONST_CONSTEXPR std::size_t image_index = 1;
	static REXLIB_CONST_CONSTEXPR std::size_t volume_index = 2;
	static REXLIB_CONST_CONSTEXPR std::size_t transform_index = 3;
	static REXLIB_CONST_CONSTEXPR std::size_t shift_index = 4;
	static REXLIB_CONST_CONSTEXPR std::size_t transfer_index = 5;
	static REXLIB_CONST_CONSTEXPR std::size_t radial_index = 6;
	static REXLIB_CONST_CONSTEXPR std::size_t mark_index = 7;

	template <typename T>
	static T get_skipping_mark() noexcept
	{
		return T(0);
	}
};

/**
 * @brief Run one task over the kept slices of a tilt case, with a mark
 * for every tilt image of every particle.
 *
 * @param marks The marks, laid out (particle, tilt).
 * @return std::vector<double> The scores.
 */
std::vector<double> run_marked_task(
	const matching_case<double> &data,
	const em::gridding_window &gridding,
	const std::vector<double> &marks
)
{
	using statistic_type = marked_score_statistic;

	auto descriptors = make_matching_descriptors(data);
	descriptors.push_back(make_descriptor<double>({ 2, 3, 1, 1 }, false));
	const std::array<operand_descriptor, 1> outputs = {{ descriptors[0] }};
	const std::array<std::size_t, 8> core_ranks = {{
		0, 2, 3, 2, 1, 1, 1, 0
	}};
	const std::array<std::size_t, 2> shift_inputs = {{
		statistic_type::shift_index,
		statistic_type::mark_index
	}};
	const slice_matching_layout_plan plan(
		make_span(outputs),
		make_span(descriptors),
		make_span(core_ranks),
		statistic_type::image_index,
		statistic_type::volume_index,
		statistic_type::transform_index,
		make_span(shift_inputs)
	);

	const auto n = data.get_slice_extent();
	const slice_extractor<double> extractor(
		gridding,
		make_matched_slice_core(n),
		plan.get_input_core(statistic_type::volume_index),
		plan.get_input_core(statistic_type::transform_index)
	);
	const slice_disc call_disc(n, widest_shell_of(data));
	const auto transfers = ctf_transfer::make_table(
		ctf_phase_coefficients(make_optics(), case_pixel_size, n),
		plan.get_input_core(statistic_type::transfer_index),
		plan.get_input_layout(statistic_type::transfer_index),
		data.get_parameters().data(),
		call_disc,
		slice_matching_tuning(),
		loop_schedule()
	);

	std::vector<double> result(data.get_scores().size(), -7.0);
	const auto operands = std::make_tuple(
		data.get_scores().data(),
		data.get_images().data(),
		data.get_volumes().data(),
		data.get_transforms().data(),
		data.get_shifts().data(),
		data.get_parameters().data(),
		data.get_radial().data(),
		marks.data()
	);
	slice_matching_task<double, ctf_transfer, statistic_type> task(
		plan, extractor, call_disc, transfers, loop_schedule()
	);
	const auto kept_count =
		plan.get_kept_slice_layout().compute_element_count();
	for (std::size_t kept = 0; kept < kept_count; ++kept)
	{
		task.run(kept, std::make_tuple(result.data()), operands);
	}
	return result;
}

/**
 * @brief Run one task over kept slices of a case.
 *
 * @param last_shell The last shell of the disc of the call.
 * @param order The kept slices to run, in the order to run them.
 * @param inner The threads the task spreads the inside of a run over.
 * @return std::vector<T> The scores.
 */
template <typename T>
std::vector<T> run_task(
	const matching_case<T> &data,
	const em::gridding_window &gridding,
	std::ptrdiff_t last_shell,
	const std::vector<std::size_t> &order,
	const loop_schedule &inner
)
{
	const auto plan = make_matching_plan(data);
	const auto n = data.get_slice_extent();
	const slice_extractor<T> extractor(
		gridding,
		make_matched_slice_core(n),
		plan.get_input_core(slice_score_statistic::volume_index),
		plan.get_input_core(slice_score_statistic::transform_index)
	);
	const slice_disc call_disc(n, last_shell);
	const auto transfers = ctf_transfer::make_table(
		ctf_phase_coefficients(make_optics(), case_pixel_size, n),
		plan.get_input_core(slice_score_statistic::transfer_index),
		plan.get_input_layout(slice_score_statistic::transfer_index),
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
	slice_matching_task<T, ctf_transfer, slice_score_statistic> task(
		plan, extractor, call_disc, transfers, inner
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
	const loop_schedule &inner
)
{
	const auto plan = make_matching_plan(data);
	std::vector<std::size_t> order(
		plan.get_kept_slice_layout().compute_element_count()
	);
	std::iota(order.begin(), order.end(), std::size_t(0));
	return run_task(data, gridding, last_shell, order, inner);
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
	"slice_matching_task should add the reduced slices that have a "
	"hypothesis to match, and not read the images of the others",
	"[slice_matching_task]"
)
{
	const auto not_a_number = std::numeric_limits<double>::quiet_NaN();
	const auto gridding = em::gridding_window::linear();
	const std::size_t n = 6;
	auto data = make_tilt_case<double>(n, 2 * n, 91);
	const auto &scores = data.get_scores();
	const auto every = run_marked_task(
		data, gridding, { 1, 1, 1, 1, 1, 1 }
	);
	const auto without_second = run_marked_task(
		data, gridding, { 1, 0, 1, 1, 1, 1 }
	);

	// The second tilt image of the first particle.
	const auto image_size = n * (n / 2 + 1);
	auto &images = data.get_images();
	std::fill_n(
		images.begin() + image_size,
		image_size,
		std::complex<double>(not_a_number, not_a_number)
	);
	const auto only_second = run_marked_task(
		data, gridding, { 0, 1, 0, 1, 1, 1 }
	);
	const auto skipped = run_marked_task(
		data, gridding, { 1, 0, 1, 1, 1, 1 }
	);

	CHECK( identical_scores(skipped, without_second) );
	// The scores are laid out (particle, orientation, shift), 4 of them
	// per particle.
	for (std::size_t i = 0; i < 4; ++i)
	{
		CHECK( std::isnan(only_second[i]) );
		CHECK( skipped[i] != every[i] );
	}
	for (std::size_t i = 4; i < scores.size(); ++i)
	{
		CHECK( skipped[i] == every[i] );
		CHECK( only_second[i] == every[i] );
	}
}

TEST_CASE(
	"slice_matching_task should copy the accumulators of a kept slice "
	"whose every hypothesis is skipped",
	"[slice_matching_task]"
)
{
	const auto data = make_tilt_case<double>(6, 12, 92);
	const auto every = run_marked_task(
		data, em::gridding_window::linear(), { 0, 0, 0, 1, 1, 1 }
	);

	const auto &scores = data.get_scores();
	for (std::size_t i = 0; i < 4; ++i)
	{
		CHECK( every[i] == scores[i] );
	}
	for (std::size_t i = 4; i < scores.size(); ++i)
	{
		CHECK( every[i] != scores[i] );
	}
}
