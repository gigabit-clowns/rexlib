// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/programs/reconstruction/insert_ctf_slices/ctf_weight.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>

#include <type_traits>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using Catch::Matchers::WithinAbs;

TEST_CASE(
	"ctf_weight should name the inputs of insert_ctf_slices",
	"[ctf_weight]"
)
{
	STATIC_CHECK( ctf_weight::transform_index == 3 );
	STATIC_CHECK(
		std::is_same<
			ctf_weight::state_input_indices_type,
			std::index_sequence<5>
		>::value
	);
	STATIC_CHECK( ctf_weight::shift_index == 4 );
	STATIC_CHECK( ctf_weight::weight_index == 6 );
	STATIC_CHECK( ctf_weight::radial_index == 7 );
}

TEST_CASE(
	"ctf_weight should derive the coefficients of the operation and the "
	"extent of its slices",
	"[ctf_weight]"
)
{
	const em::ctf_optics optics(200, 2.0, 0.07);
	const auto parameters = ctf_weight::make_parameters(
		em::insert_ctf_slices_operation(
			em::gridding_window::linear(),
			optics,
			1.25
		),
		96
	);

	const auto expected = make_ctf_phase_coefficients(optics, 1.25, 96);
	CHECK( parameters.get_defocus_scale() == expected.get_defocus_scale() );
	CHECK( parameters.get_aberration() == expected.get_aberration() );
	CHECK(
		parameters.get_amplitude_phase() == expected.get_amplitude_phase()
	);
}

TEST_CASE(
	"ctf_weight should give the numerator the CTF and the denominator its "
	"square",
	"[ctf_weight]"
)
{
	const em::ctf_optics optics(300, 2.7, 0.1);
	const auto parameters = make_ctf_phase_coefficients(optics, 1.5, 64);
	// Strided by 2, so that the stride of the core is honoured.
	const std::vector<float> ctf = {
		15000, -1, 12000, -1, 0.4f, -1, 0.2f, -1
	};
	const ctf_weight::slice_state<float> state(
		parameters,
		ctf.data(),
		operand_core(1, { 4, 0, 0 }, { 2, 0, 0 })
	);
	const portable::contrast_transfer_function_2d<float> expected(
		parameters,
		15000, 12000, 0.4f, 0.2f
	);
	std::vector<float> numerator(3);
	std::vector<float> denominator(3);

	ctf_weight::fill(
		state, 5, 5.0, 10, 3, numerator.data(), denominator.data()
	);

	for (std::size_t i = 0; i < 3; ++i)
	{
		const auto value = expected(10.0f + static_cast<float>(i), 5.0f);
		CHECK_THAT( numerator[i], WithinAbs(value, 1e-6) );
		CHECK_THAT( denominator[i], WithinAbs(value * value, 1e-6) );
	}
}
