// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/ctf_transfer_table.hpp>

#include <backends/cpu/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>

#include <array>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

const std::size_t transfer_image_size = 8 * 5;

ctf_transfer_evaluator<float> make_evaluator()
{
	return ctf_transfer_evaluator<float>(
		make_ctf_phase_coefficients(em::ctf_optics(300, 2.7, 0.1), 1.5, 8),
		operand_core(1, {{ 4, 1, 1 }}, {{ 1, 0, 0 }}),
		slice_disc(8, 3)
	);
}

/**
 * @brief The parameters of three elements, stored backwards after two
 * unused values.
 */
std::vector<float> make_parameters()
{
	return {
		-1, -1,
		9000, 8000, 0.1f, 0.3f,
		15000, 12000, 0.4f, 0.2f,
		20000, 21000, 1.2f, 0.0f
	};
}

joint_layout make_elements()
{
	const std::array<std::size_t, 1> extents = {{ 3 }};
	const std::array<std::ptrdiff_t, 1> strides = {{ -4 }};
	joint_layout_builder builder;
	builder.add_operand(make_span(extents), make_span(strides), 10);
	return builder.build();
}

std::vector<float> evaluate(const std::vector<float> &parameters, int first)
{
	std::vector<float> image(transfer_image_size, 0.0f);
	make_evaluator().evaluate(parameters.data() + first, image.data());
	return image;
}

} // anonymous namespace

TEST_CASE(
	"ctf_transfer_table should hold the image of every element when they "
	"fit the budget",
	"[ctf_transfer_table]"
)
{
	const auto parameters = make_parameters();
	const auto elements = make_elements();

	const ctf_transfer_table<float> table(
		make_evaluator(),
		elements,
		parameters.data(),
		3 * transfer_image_size * sizeof(float),
		loop_schedule()
	);

	REQUIRE( table.holds_images() );
	CHECK( table.get_evaluator().get_image_size() == transfer_image_size );
	const std::array<int, 3> firsts = {{ 10, 6, 2 }};
	for (std::size_t index = 0; index < 3; ++index)
	{
		const auto *image = table.get_image(index);
		CHECK(
			std::vector<float>(image, image + transfer_image_size) ==
			evaluate(parameters, firsts[index])
		);
	}
}

TEST_CASE(
	"ctf_transfer_table should hold no image when they exceed the budget",
	"[ctf_transfer_table]"
)
{
	const auto parameters = make_parameters();
	const auto elements = make_elements();

	const ctf_transfer_table<float> table(
		make_evaluator(),
		elements,
		parameters.data(),
		3 * transfer_image_size * sizeof(float) - 1,
		loop_schedule()
	);

	CHECK_FALSE( table.holds_images() );
	CHECK( table.get_evaluator().get_image_size() == transfer_image_size );
}
