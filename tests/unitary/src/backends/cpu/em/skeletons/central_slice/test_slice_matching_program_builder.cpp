// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

// editorconfig-checker-disable-next-line
#include <backends/cpu/em/skeletons/central_slice/slice_matching_program_builder.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/em/skeletons/central_slice/ctf_transfer.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_likelihood_statistic.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/cpu/hardware/cpu_command_queue.hpp>

#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/alignment/match_ctf_slices_likelihood_operation.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include "../../../hardware/mock/serial_pool.hpp"
#include "fixtures/slice_matching_operands.hpp"

#include <cstddef>
#include <limits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

/**
 * @brief Build the program of match_ctf_slices_likelihood and run it over the
 * operands of a case.
 *
 * @param in_place Whether the output is the scores themselves.
 */
template <typename T>
std::vector<T> run_matching_program(
	const matching_case<T> &data,
	const em::gridding_window &gridding,
	thread_pool &pool,
	bool in_place = false
)
{
	using builder_type = slice_matching_program_builder<
		em::match_ctf_slices_likelihood_operation,
		ctf_transfer,
		slice_likelihood_statistic
	>;

	const matching_operands<T> operands(data, in_place);
	const builder_type builder;
	cpu_command_queue queue(get_serial_pool());
	const auto program = builder.build(
		em::match_ctf_slices_likelihood_operation(
			gridding, make_optics(), case_pixel_size
		),
		make_span(operands.get_output_descriptors()),
		make_span(operands.get_input_descriptors()),
		queue,
		nullptr
	);
	REQUIRE( program != nullptr );
	return operands.execute(dynamic_cast<cpu_program&>(*program), pool);
}

} // anonymous namespace

TEST_CASE(
	"the match_ctf_slices_likelihood program should match as the contract "
	"states, for either parity and every window",
	"[slice_matching_program_builder]"
)
{
	const auto n = GENERATE(std::size_t(6), std::size_t(7));
	const auto padding = GENERATE(std::size_t(1), std::size_t(2));
	const auto gridding = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(1.5, 6.0)
	);
	INFO(
		"n = " << n << ", N = " << padding * n << ", window "
		<< gridding.get_profile()
	);
	const auto data = make_search_case<double>(n, padding * n, 51);

	check_scores_close(
		run_matching_program(data, gridding, *get_serial_pool()),
		reference_scores(data, gridding),
		1e-10
	);
}

TEST_CASE(
	"the match_ctf_slices_likelihood program should sum the batch axes the "
	"scores lack or hold with one element",
	"[slice_matching_program_builder]"
)
{
	const auto gridding = em::gridding_window::linear();

	SECTION( "tilts with a transform each" )
	{
		const auto data = make_tilt_case<double>(6, 12, 52);

		check_scores_close(
			run_matching_program(data, gridding, *get_serial_pool()),
			reference_scores(data, gridding),
			1e-10
		);
	}

	SECTION( "everything, into scores without batch axes" )
	{
		const matching_case<double> data(
			7,
			14,
			{{ {}, { 2, 1, 1 }, {}, { 2, 1 }, { 3 }, { 2, 1, 1 }, {} }},
			53
		);

		check_scores_close(
			run_matching_program(data, gridding, *get_serial_pool()),
			reference_scores(data, gridding),
			1e-10
		);
	}
}

TEST_CASE(
	"the match_ctf_slices_likelihood program should give the same bits on any "
	"number of threads and in place",
	"[slice_matching_program_builder]"
)
{
	const auto gridding = em::gridding_window::linear();
	auto data = make_local_case<float>(8, 16, 54);
	data.get_scores()[3] = -std::numeric_limits<float>::infinity();
	thread_pool threads(3);

	const auto serial = run_matching_program(
		data, gridding, *get_serial_pool()
	);
	const auto parallel = run_matching_program(data, gridding, threads);
	const auto in_place = run_matching_program(data, gridding, threads, true);

	CHECK( identical_scores(serial, parallel) );
	CHECK( identical_scores(serial, in_place) );
	CHECK( serial[3] == -std::numeric_limits<float>::infinity() );
	check_scores_close(serial, reference_scores(data, gridding), 1e-4);
}
