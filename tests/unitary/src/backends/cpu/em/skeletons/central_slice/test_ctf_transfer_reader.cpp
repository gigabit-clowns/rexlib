// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/ctf_transfer_reader.hpp>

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

const std::vector<float> element_parameters = {
	9000, 8000, 0.1f, 0.3f,
	15000, 12000, 0.4f, 0.2f
};

ctf_transfer_evaluator<float> make_evaluator()
{
	return ctf_transfer_evaluator<float>(
		make_ctf_phase_coefficients(em::ctf_optics(300, 2.7, 0.1), 1.5, 8),
		operand_core(1, {{ 4, 1, 1 }}, {{ 1, 0, 0 }}),
		slice_disc(8, 3)
	);
}

ctf_transfer_table<float> make_table(std::size_t byte_budget)
{
	const std::array<std::size_t, 1> extents = {{ 2 }};
	const std::array<std::ptrdiff_t, 1> strides = {{ 4 }};
	joint_layout_builder builder;
	builder.add_operand(make_span(extents), make_span(strides), 0);
	const auto elements = builder.build();
	return ctf_transfer_table<float>(
		make_evaluator(),
		elements,
		element_parameters.data(),
		byte_budget,
		loop_schedule()
	);
}

std::vector<float> evaluate(std::size_t index)
{
	std::vector<float> image(transfer_image_size, 0.0f);
	make_evaluator().evaluate(
		element_parameters.data() + 4 * index,
		image.data()
	);
	return image;
}

} // anonymous namespace

TEST_CASE(
	"ctf_transfer_reader should give the images of a table that holds them",
	"[ctf_transfer_reader]"
)
{
	const auto table = make_table(2 * transfer_image_size * sizeof(float));
	ctf_transfer_reader<float> reader(table);

	const auto *second = reader.read(element_parameters.data() + 4, 1);
	const auto *first = reader.read(element_parameters.data(), 0);

	CHECK( second == table.get_image(1) );
	CHECK( first == table.get_image(0) );
}

TEST_CASE(
	"ctf_transfer_reader should evaluate the image of an element when the "
	"table holds none",
	"[ctf_transfer_reader]"
)
{
	const auto table = make_table(0);
	ctf_transfer_reader<float> reader(table);

	const auto *second = reader.read(element_parameters.data() + 4, 1);
	CHECK(
		std::vector<float>(second, second + transfer_image_size) ==
		evaluate(1)
	);

	const auto *first = reader.read(element_parameters.data(), 0);
	CHECK(
		std::vector<float>(first, first + transfer_image_size) ==
		evaluate(0)
	);
}

TEST_CASE(
	"ctf_transfer_reader should keep the image of an element until it reads "
	"another one",
	"[ctf_transfer_reader]"
)
{
	const auto table = make_table(0);
	ctf_transfer_reader<float> reader(table);
	const std::vector<float> other = { 1000, 2000, 0.0f, 0.0f };

	const auto *image = reader.read(element_parameters.data(), 0);
	const auto *again = reader.read(other.data(), 0);

	CHECK( again == image );
	CHECK(
		std::vector<float>(again, again + transfer_image_size) ==
		evaluate(0)
	);
}
