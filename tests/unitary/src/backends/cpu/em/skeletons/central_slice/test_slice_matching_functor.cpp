// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_matching_functor.hpp>

#include <backends/cpu/em/parameters/ctf_optics/ctf_phase_coefficients.hpp>
#include <backends/cpu/em/programs/alignment/match_ctf_slices/ctf_transfer.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_layout_plan.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_matching_tuning.hpp>
#include <backends/cpu/hardware/functor_program.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include "../../../hardware/mock/serial_pool.hpp"
#include "fixtures/slice_matching_operands.hpp"

#include <algorithm>
#include <array>
#include <complex>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

const std::array<std::size_t, 7> matching_core_ranks = {{
	0, 2, 3, 2, 1, 1, 1
}};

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
	slice_matching_layout_plan plan(
		make_span(operands.get_output_descriptors()),
		make_span(operands.get_input_descriptors()),
		make_span(matching_core_ranks)
	);
	slice_matching_functor<T, ctf_transfer> functor(
		std::move(plan),
		gridding,
		ctf_phase_coefficients(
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
	"threads and with any budget of transfer images",
	"[slice_matching_functor]"
)
{
	const auto gridding = em::gridding_window::linear();
	const auto thread_count = GENERATE(std::size_t(2), std::size_t(3));
	const auto budget = GENERATE(std::size_t(1), std::size_t(1) << 30);
	thread_pool threads(thread_count);
	INFO( thread_count << " threads, a budget of " << budget << " bytes" );

	SECTION( "over reduced volumes" )
	{
		const auto data = make_search_case<float>(8, 16, 43);
		const auto expected = run_matching_functor(
			data, gridding, slice_matching_tuning(), *get_serial_pool()
		);

		const auto result = run_matching_functor(
			data, gridding, slice_matching_tuning(budget), threads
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
			data, gridding, slice_matching_tuning(budget), threads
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
			data, gridding, slice_matching_tuning(budget), threads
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
			data, gridding, slice_matching_tuning(budget), threads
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
			data, gridding, slice_matching_tuning(budget), threads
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
			data, gridding, slice_matching_tuning(budget), threads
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
