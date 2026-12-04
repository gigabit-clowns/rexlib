// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/programs/alignment/match_ctf_slices/ctf_transfer.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <type_traits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

operand_descriptor make_descriptor(std::vector<std::size_t> extents)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		numerical_type::float32,
		nullptr
	);
}

/**
 * @brief The plan of two images of extent 8 with their CTF parameters.
 */
slice_matching_layout_plan make_plan()
{
	const std::array<operand_descriptor, 1> outputs = {{
		make_descriptor({ 2 })
	}};
	const std::array<operand_descriptor, 7> inputs = {{
		make_descriptor({ 2 }),
		make_descriptor({ 2, 8, 5 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 3, 4 }),
		make_descriptor({ 2 }),
		make_descriptor({ 2, 4 }),
		make_descriptor({ 5 })
	}};
	const std::array<std::size_t, 7> core_ranks = {{ 0, 2, 3, 2, 1, 1, 1 }};
	return slice_matching_layout_plan(
		make_span(outputs), make_span(inputs), make_span(core_ranks)
	);
}

} // anonymous namespace

TEST_CASE(
	"ctf_transfer should name the inputs of match_ctf_slices",
	"[ctf_transfer]"
)
{
	STATIC_CHECK( ctf_transfer::parameter_index == 5 );
	STATIC_CHECK( ctf_transfer::radial_index == 6 );
	STATIC_CHECK(
		std::is_same<
			ctf_transfer::table_type<float>,
			ctf_transfer_table<float>
		>::value
	);
	STATIC_CHECK(
		std::is_same<
			ctf_transfer::reader_type<float>,
			ctf_transfer_reader<float>
		>::value
	);
}

TEST_CASE(
	"ctf_transfer should derive the coefficients of the operation and the "
	"extent of its slices",
	"[ctf_transfer]"
)
{
	const em::ctf_optics optics(200, 2.0, 0.07);
	const auto parameters = ctf_transfer::make_parameters(
		em::match_ctf_slices_operation(
			em::gridding_window::linear(),
			optics,
			1.25
		),
		96
	);

	const ctf_phase_coefficients expected(optics, 1.25, 96);
	CHECK( parameters.get_defocus_scale() == expected.get_defocus_scale() );
	CHECK( parameters.get_aberration() == expected.get_aberration() );
	CHECK(
		parameters.get_amplitude_phase() == expected.get_amplitude_phase()
	);
}

TEST_CASE(
	"ctf_transfer should make the table of the CTF parameters of a plan, "
	"within the budget of the tuning",
	"[ctf_transfer]"
)
{
	const auto plan = make_plan();
	const ctf_transfer::parameters_type parameters(
		em::ctf_optics(300, 2.7, 0.1), 1.5, 8
	);
	const slice_disc disc(8, 3);
	const std::vector<float> ctf = {
		9000, 8000, 0.1f, 0.3f,
		15000, 12000, 0.4f, 0.2f
	};
	const ctf_transfer_evaluator<float> evaluator(
		parameters, plan.get_input_core(5), disc
	);
	std::vector<float> expected(8 * 5, 0.0f);
	evaluator.evaluate(ctf.data() + 4, expected.data());

	const auto table = ctf_transfer::make_table(
		parameters,
		plan,
		ctf.data(),
		disc,
		slice_matching_tuning(2 * 8 * 5 * sizeof(float)),
		loop_schedule()
	);
	const auto none = ctf_transfer::make_table(
		parameters,
		plan,
		ctf.data(),
		disc,
		slice_matching_tuning(8 * 5 * sizeof(float)),
		loop_schedule()
	);

	REQUIRE( table.holds_images() );
	const auto *image = table.get_image(1);
	CHECK( std::vector<float>(image, image + 8 * 5) == expected );
	CHECK_FALSE( none.holds_images() );
}
