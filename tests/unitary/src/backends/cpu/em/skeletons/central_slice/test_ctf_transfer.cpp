// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/ctf_transfer.hpp>

#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/alignment/correlate_ctf_slices_operation.hpp>
#include <rexlib/em/ops/alignment/match_ctf_slices_likelihood_operation.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <array>
#include <cstddef>
#include <type_traits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

/**
 * @brief The layout of the CTF parameters of two images.
 */
joint_layout make_elements()
{
	const std::array<std::size_t, 1> extents = {{ 2 }};
	const std::array<std::ptrdiff_t, 1> strides = {{ 4 }};
	joint_layout_builder builder;
	builder.add_operand(make_span(extents), make_span(strides), 0);
	return builder.build();
}

} // anonymous namespace

TEST_CASE(
	"ctf_transfer should name the table and the reader of its images, and "
	"read an input",
	"[ctf_transfer]"
)
{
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
	STATIC_CHECK( ctf_transfer::has_input_type::value );
}

TEST_CASE(
	"ctf_transfer should derive the coefficients of an operation that has "
	"optics and a pixel size, and the extent of its slices",
	"[ctf_transfer]"
)
{
	const em::ctf_optics optics(200, 2.0, 0.07);
	const auto window = em::gridding_window::linear();
	const auto expected = make_ctf_phase_coefficients(optics, 1.25, 96);

	SECTION( "a matching" )
	{
		const auto parameters = ctf_transfer::make_parameters(
			em::match_ctf_slices_likelihood_operation(window, optics, 1.25),
			96
		);

		CHECK(
			parameters.get_defocus_scale() == expected.get_defocus_scale()
		);
		CHECK( parameters.get_aberration() == expected.get_aberration() );
		CHECK(
			parameters.get_amplitude_phase() ==
			expected.get_amplitude_phase()
		);
	}

	SECTION( "a correlation" )
	{
		const auto parameters = ctf_transfer::make_parameters(
			em::correlate_ctf_slices_operation(window, optics, 1.25),
			96
		);

		CHECK(
			parameters.get_defocus_scale() == expected.get_defocus_scale()
		);
		CHECK( parameters.get_aberration() == expected.get_aberration() );
		CHECK(
			parameters.get_amplitude_phase() ==
			expected.get_amplitude_phase()
		);
	}
}

TEST_CASE(
	"ctf_transfer should make the table of the CTF parameters of a call, "
	"within the budget of the tuning",
	"[ctf_transfer]"
)
{
	const operand_core core(1, {{ 4, 1, 1 }}, {{ 1, 0, 0 }});
	const auto elements = make_elements();
	const auto parameters = make_ctf_phase_coefficients(
		em::ctf_optics(300, 2.7, 0.1), 1.5, 8
	);
	const slice_disc disc(8, 3);
	const std::vector<float> ctf = {
		9000, 8000, 0.1f, 0.3f,
		15000, 12000, 0.4f, 0.2f
	};
	const ctf_transfer_evaluator<float> evaluator(parameters, core, disc);
	std::vector<float> expected(8 * 5, 0.0f);
	evaluator.evaluate(ctf.data() + 4, expected.data());

	const auto table = ctf_transfer::make_table(
		parameters,
		core,
		elements,
		ctf.data(),
		disc,
		slice_matching_tuning(2 * 8 * 5 * sizeof(float), 0, 0),
		loop_schedule()
	);
	const auto none = ctf_transfer::make_table(
		parameters,
		core,
		elements,
		ctf.data(),
		disc,
		slice_matching_tuning(8 * 5 * sizeof(float), 0, 0),
		loop_schedule()
	);

	REQUIRE( table.holds_images() );
	const auto *image = table.get_image(1);
	CHECK( std::vector<float>(image, image + 8 * 5) == expected );
	CHECK_FALSE( none.holds_images() );
}
