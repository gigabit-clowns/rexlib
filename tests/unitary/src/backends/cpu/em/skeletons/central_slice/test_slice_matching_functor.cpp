// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_matching_functor.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_likelihood_statistic.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/dispatch/slice_matching_layout_plan.hpp>
#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>
#include <backends/cpu/em/skeletons/central_slice/ctf_transfer.hpp>
#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volumes.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_matching_tuning.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_shell_statistic.hpp>
#include <backends/cpu/hardware/functor_program.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include "../../../hardware/mock/serial_pool.hpp"
#include "fixtures/slice_correlation_operands.hpp"
#include "fixtures/slice_matching_operands.hpp"

#include <algorithm>
#include <complex>
#include <cstddef>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

/**
 * @brief Run a functor over the operands of a case.
 */
template <typename T>
std::vector<T> run_matching_functor(
	const matching_case<T> &data,
	const em::gridding_window &gridding,
	const slice_matching_tuning &tuning,
	thread_pool &pool
)
{
	const matching_operands<T> operands(data, false);
	auto plan = make_matching_plan(
		make_span(operands.get_output_descriptors()),
		make_span(operands.get_input_descriptors())
	);
	slice_matching_functor<T, ctf_transfer, slice_likelihood_statistic> functor(
		std::move(plan),
		operands.get_input_descriptors()[
			slice_likelihood_statistic::volume_index
		],
		std::make_shared<prepared_slice_volumes<T>>(),
		gridding,
		make_ctf_phase_coefficients(
			make_optics(), case_pixel_size, data.get_slice_extent()
		),
		tuning
	);

	const auto program = make_functor_program(
		std::move(functor),
		type_list<T>(),
		type_list<T, std::complex<T>, std::complex<T>, T, T, T, T>()
	);
	return operands.execute(*program, pool);
}

/**
 * @brief Run a correlating functor over the operands of a case, whose
 * scores are the weights of the hypotheses.
 *
 * @param sum_batch The batch extents of the accumulators, which start at
 * 0.
 * @return The cross sums and the power sums.
 */
template <typename T>
std::pair<std::vector<T>, std::vector<T>> run_correlation_functor(
	const matching_case<T> &data,
	const std::vector<std::size_t> &sum_batch,
	const em::gridding_window &gridding,
	const slice_matching_tuning &tuning,
	thread_pool &pool
)
{
	const correlation_operands<T> operands(data, sum_batch);
	auto plan = make_correlation_plan(
		make_span(operands.get_output_descriptors()),
		make_span(operands.get_input_descriptors())
	);
	slice_matching_functor<T, ctf_transfer, slice_shell_statistic> functor(
		std::move(plan),
		operands.get_input_descriptors()[slice_shell_statistic::volume_index],
		std::make_shared<prepared_slice_volumes<T>>(),
		gridding,
		make_ctf_phase_coefficients(
			make_optics(), case_pixel_size, data.get_slice_extent()
		),
		tuning
	);

	const auto program = make_functor_program(
		std::move(functor),
		type_list<T, T>(),
		type_list<
			T, T, std::complex<T>, std::complex<T>, T, T, T, T, T
		>()
	);
	return operands.execute(*program, pool);
}

/**
 * @brief Give a case a weight of 0 in one hypothesis out of three.
 */
template <typename T>
void skip_every_third(matching_case<T> &data)
{
	auto &weights = data.get_scores();
	for (std::size_t i = 0; i < weights.size(); i += 3)
	{
		weights[i] = T(0);
	}
}

} // anonymous namespace

TEST_CASE(
	"slice_matching_functor should match as the contract states",
	"[slice_matching_functor]"
)
{
	const auto n = GENERATE(std::size_t(6), std::size_t(7));
	const auto gridding = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(1.5, 6.0)
	);
	INFO( "n = " << n << ", window " << gridding.get_profile() );

	SECTION( "over reduced volumes" )
	{
		const auto data = make_search_case<double>(n, 2 * n, 41);

		check_scores_close(
			run_matching_functor(
				data, gridding, slice_matching_tuning(), *get_serial_pool()
			),
			reference_scores(data, gridding),
			1e-10
		);
	}

	SECTION( "over reduced tilts" )
	{
		const auto data = make_tilt_case<double>(n, 2 * n, 42);

		check_scores_close(
			run_matching_functor(
				data, gridding, slice_matching_tuning(), *get_serial_pool()
			),
			reference_scores(data, gridding),
			1e-10
		);
	}
}

TEST_CASE(
	"slice_matching_functor should give the same bits on any number of "
	"threads and with any tuning",
	"[slice_matching_functor]"
)
{
	const auto gridding = em::gridding_window::linear();
	const auto thread_count = GENERATE(std::size_t(2), std::size_t(3));
	const auto tuning = GENERATE(
		slice_matching_tuning(1, 1, 1),
		slice_matching_tuning(std::size_t(1) << 30, std::size_t(1) << 30, 1),
		slice_matching_tuning()
	);
	thread_pool threads(thread_count);
	INFO(
		thread_count << " threads, budgets of " <<
		tuning.get_transfer_byte_budget() << " and " <<
		tuning.get_sum_byte_budget() << " bytes, " <<
		tuning.get_slices_per_thread() << " slices per thread"
	);

	SECTION( "over reduced volumes" )
	{
		const auto data = make_search_case<float>(8, 16, 43);
		const auto expected = run_matching_functor(
			data, gridding, slice_matching_tuning(), *get_serial_pool()
		);

		const auto result = run_matching_functor(
			data, gridding, tuning, threads
		);

		CHECK( identical_scores(result, expected) );
		check_scores_close(result, reference_scores(data, gridding), 1e-4);
	}

	SECTION( "over reduced tilts" )
	{
		const auto data = make_tilt_case<float>(7, 14, 44);
		const auto expected = run_matching_functor(
			data, gridding, slice_matching_tuning(), *get_serial_pool()
		);

		const auto result = run_matching_functor(
			data, gridding, tuning, threads
		);

		CHECK( identical_scores(result, expected) );
	}

	SECTION( "over seven kept slices" )
	{
		// The batch axes are (image, transform, shift).
		const matching_case<float> data(
			6,
			12,
			{{
				{ 2, 7, 2 },
				{ 2, 1, 1 },
				{},
				{ 7, 1 },
				{ 2 },
				{ 2, 1, 1 },
				{}
			}},
			47
		);
		const auto expected = run_matching_functor(
			data, gridding, slice_matching_tuning(), *get_serial_pool()
		);

		const auto result = run_matching_functor(
			data, gridding, tuning, threads
		);

		CHECK( identical_scores(result, expected) );
		check_scores_close(result, reference_scores(data, gridding), 1e-4);
	}

	SECTION( "over two kept slices of five images" )
	{
		// The batch axes are (image, transform, shift).
		const matching_case<float> data(
			6,
			12,
			{{
				{ 5, 2, 2 },
				{ 5, 1, 1 },
				{},
				{ 2, 1 },
				{ 2 },
				{ 5, 1, 1 },
				{}
			}},
			49
		);
		const auto expected = run_matching_functor(
			data, gridding, slice_matching_tuning(), *get_serial_pool()
		);

		const auto result = run_matching_functor(
			data, gridding, tuning, threads
		);

		CHECK( identical_scores(result, expected) );
		check_scores_close(result, reference_scores(data, gridding), 1e-4);
	}

	SECTION( "over one kept slice of images that add to one score" )
	{
		// The batch axes are (image, shift), the images summed.
		const matching_case<float> data(
			6,
			12,
			{{
				{ 1, 2 },
				{ 4, 1 },
				{},
				{},
				{ 2 },
				{ 4, 1 },
				{}
			}},
			50
		);
		const auto expected = run_matching_functor(
			data, gridding, slice_matching_tuning(), *get_serial_pool()
		);

		const auto result = run_matching_functor(
			data, gridding, tuning, threads
		);

		CHECK( identical_scores(result, expected) );
		check_scores_close(result, reference_scores(data, gridding), 1e-4);
	}

	SECTION( "over images that add to one score" )
	{
		// The batch axes are (transform, image, shift), the images summed.
		const matching_case<float> data(
			6,
			12,
			{{
				{ 3, 1, 2 },
				{ 4, 1 },
				{},
				{ 3, 1, 1 },
				{ 2 },
				{ 4, 1 },
				{}
			}},
			48
		);
		const auto expected = run_matching_functor(
			data, gridding, slice_matching_tuning(), *get_serial_pool()
		);

		const auto result = run_matching_functor(
			data, gridding, tuning, threads
		);

		CHECK( identical_scores(result, expected) );
		check_scores_close(result, reference_scores(data, gridding), 1e-4);
	}

	SECTION( "over twelve slices that add to one score" )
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
			49
		);
		const auto expected = run_matching_functor(
			data, gridding, slice_matching_tuning(), *get_serial_pool()
		);

		const auto result = run_matching_functor(
			data, gridding, tuning, threads
		);

		CHECK( identical_scores(result, expected) );
		check_scores_close(result, reference_scores(data, gridding), 1e-4);
	}
}

TEST_CASE(
	"slice_matching_functor should read each image up to the last shell "
	"of its own radial weights",
	"[slice_matching_functor]"
)
{
	const auto not_a_number = std::numeric_limits<double>::quiet_NaN();
	const auto gridding = em::gridding_window::linear();
	// The radial weights of the first image reach shell 3, with a 0 at
	// shell 2. Those of the second image end at shell 1.
	auto data = make_local_case<double>(6, 12, 45);
	auto &radial = data.get_radial();
	radial[2] = 0.0;
	radial[4 + 2] = 0.0;
	radial[4 + 3] = 0.0;
	// The sample (k_x, k_y) = (2, 0) of the second image, on shell 2.
	data.get_images()[6 * 4 + 2] =
		std::complex<double>(not_a_number, not_a_number);

	const auto result = run_matching_functor(
		data, gridding, slice_matching_tuning(), *get_serial_pool()
	);

	for (const auto value : result)
	{
		CHECK( value == value );
	}
	check_scores_close(result, reference_scores(data, gridding), 1e-10);
}

TEST_CASE(
	"slice_matching_functor should copy the scores when every radial "
	"weight is 0",
	"[slice_matching_functor]"
)
{
	auto data = make_search_case<float>(6, 12, 46);
	std::fill(data.get_radial().begin(), data.get_radial().end(), 0.0f);
	data.get_scores()[4] = -std::numeric_limits<float>::infinity();
	data.get_volumes()[0] = std::numeric_limits<float>::quiet_NaN();
	thread_pool threads(2);

	const auto result = run_matching_functor(
		data,
		em::gridding_window::linear(),
		slice_matching_tuning(),
		threads
	);

	CHECK( identical_scores(result, data.get_scores()) );
}

TEST_CASE(
	"slice_matching_functor should correlate, under weights of 1, sums "
	"whose 2 cross - power added over the shells is what it adds to a "
	"score",
	"[slice_matching_functor]"
)
{
	const std::size_t n = GENERATE(std::size_t(6), std::size_t(7));
	const auto h = n / 2 + 1;
	const auto gridding = em::gridding_window::linear();
	const auto data = GENERATE_COPY(
		make_search_case<double>(n, 2 * n, 51),
		make_tilt_case<double>(n, 2 * n, 52)
	);
	const auto scores = run_matching_functor(
		data, gridding, slice_matching_tuning(), *get_serial_pool()
	);

	auto unit = data;
	std::fill(unit.get_scores().begin(), unit.get_scores().end(), 1.0);
	const auto sums = run_correlation_functor(
		unit,
		data.get_batch(0),
		gridding,
		slice_matching_tuning(),
		*get_serial_pool()
	);

	REQUIRE( sums.first.size() == scores.size() * h );
	auto rebuilt = data.get_scores();
	for (std::size_t element = 0; element < rebuilt.size(); ++element)
	{
		for (std::size_t shell = 0; shell < h; ++shell)
		{
			rebuilt[element] +=
				2.0 * sums.first[element * h + shell] -
				sums.second[element * h + shell];
		}
	}
	check_scores_close(rebuilt, scores, 1e-10);
}

TEST_CASE(
	"slice_matching_functor should correlate with the same bits on any "
	"number of threads and with any tuning",
	"[slice_matching_functor]"
)
{
	const auto gridding = em::gridding_window::linear();
	const auto thread_count = GENERATE(std::size_t(2), std::size_t(3));
	const auto tuning = GENERATE(
		slice_matching_tuning(1, 1, 1),
		slice_matching_tuning(std::size_t(1) << 30, std::size_t(1) << 30, 1),
		slice_matching_tuning()
	);
	thread_pool threads(thread_count);
	INFO(
		thread_count << " threads, budgets of " <<
		tuning.get_transfer_byte_budget() << " and " <<
		tuning.get_sum_byte_budget() << " bytes, " <<
		tuning.get_slices_per_thread() << " slices per thread"
	);

	SECTION( "over reduced volumes" )
	{
		auto data = make_search_case<float>(8, 16, 53);
		skip_every_third(data);
		const auto expected = run_correlation_functor(
			data,
			data.get_batch(0),
			gridding,
			slice_matching_tuning(),
			*get_serial_pool()
		);

		const auto result = run_correlation_functor(
			data,
			data.get_batch(0),
			gridding,
			tuning,
			threads
		);

		CHECK( result == expected );
	}

	SECTION( "over reduced tilts" )
	{
		auto data = make_tilt_case<float>(8, 16, 54);
		skip_every_third(data);
		const auto expected = run_correlation_functor(
			data,
			data.get_batch(0),
			gridding,
			slice_matching_tuning(),
			*get_serial_pool()
		);

		const auto result = run_correlation_functor(
			data,
			data.get_batch(0),
			gridding,
			tuning,
			threads
		);

		CHECK( result == expected );
	}

	SECTION( "over every axis" )
	{
		auto data = make_search_case<float>(8, 16, 55);
		skip_every_third(data);
		const auto expected = run_correlation_functor(
			data, {}, gridding, slice_matching_tuning(), *get_serial_pool()
		);

		const auto result = run_correlation_functor(
			data, {}, gridding, tuning, threads
		);

		CHECK( result == expected );
	}
}
