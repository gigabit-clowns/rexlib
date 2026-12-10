// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/skeletons/central_slice/ctf_transfer_evaluator.hpp>

#include <backends/cpu/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>

#include <rexlib/backends/portable/em/parameters/ctf_optics/contrast_transfer_function_2d.hpp> // editorconfig-checker-disable-line

#include <rexlib/em/ops/parameters/ctf_optics.hpp>

#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using Catch::Matchers::WithinAbs;

namespace
{

const double untouched = -77.0;

portable::ctf_phase_coefficients make_coefficients(std::size_t extent)
{
	return make_ctf_phase_coefficients(em::ctf_optics(300, 2.7, 0.1), 1.5, extent);
}

operand_core make_ctf_core(std::ptrdiff_t stride)
{
	return operand_core(1, {{ 4, 1, 1 }}, {{ stride, 0, 0 }});
}

} // anonymous namespace

TEST_CASE(
	"ctf_transfer_evaluator should size an image as the half spectrum of a "
	"slice",
	"[ctf_transfer_evaluator]"
)
{
	const ctf_transfer_evaluator<double> evaluator(
		make_coefficients(9),
		make_ctf_core(1),
		slice_disc(9, 2)
	);

	CHECK( evaluator.get_image_size() == 9 * 5 );
}

TEST_CASE(
	"ctf_transfer_evaluator should evaluate the CTF at the samples of the "
	"disc and leave the others as they are",
	"[ctf_transfer_evaluator]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const auto h = n / 2 + 1;
	const auto coefficients = make_coefficients(n);
	const slice_disc disc(n, 2);
	const std::vector<double> ctf = { 15000, 12000, 0.4, 0.2 };
	const portable::contrast_transfer_function_2d<double> expected(
		coefficients, 15000, 12000, 0.4, 0.2
	);
	const ctf_transfer_evaluator<double> evaluator(
		coefficients, make_ctf_core(1), disc
	);
	std::vector<double> image(n * h, untouched);

	evaluator.evaluate(ctf.data(), image.data());

	for (std::size_t row = 0; row < n; ++row)
	{
		const auto covered =
			static_cast<std::size_t>(disc.get_column_count(row));
		const auto k_y = static_cast<double>(disc.get_frequency(row));
		for (std::size_t column = 0; column < h; ++column)
		{
			if (column < covered)
			{
				CHECK_THAT(
					image[row * h + column],
					WithinAbs(expected(static_cast<double>(column), k_y), 1e-12)
				);
			}
			else
			{
				CHECK( image[row * h + column] == untouched );
			}
		}
	}
}

TEST_CASE(
	"ctf_transfer_evaluator should read parameters that are not contiguous",
	"[ctf_transfer_evaluator]"
)
{
	const auto coefficients = make_coefficients(8);
	const slice_disc disc(8, 3);
	const std::vector<float> contiguous = { 15000, 12000, 0.4f, 0.2f };
	const std::vector<float> spaced = {
		15000, -1, 12000, -1, 0.4f, -1, 0.2f, -1
	};
	std::vector<float> expected(8 * 5, 0.0f);
	std::vector<float> image(8 * 5, 0.0f);
	ctf_transfer_evaluator<float>(
		coefficients, make_ctf_core(1), disc
	).evaluate(contiguous.data(), expected.data());

	ctf_transfer_evaluator<float>(
		coefficients, make_ctf_core(2), disc
	).evaluate(spaced.data(), image.data());

	CHECK( image == expected );
}
