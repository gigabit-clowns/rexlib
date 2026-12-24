// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_likelihood_tally.hpp>

#include <backends/cpu/em/skeletons/central_slice/shift_selection.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_likelihood_statistic.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_match_kernel.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_match_weights.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_operand_cores.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/slice_matching_layout_plan.hpp>
#include <rexlib/core/span.hpp>

#include "fixtures/slice_matching_operands.hpp"

#include <array>
#include <complex>
#include <cstddef>
#include <limits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

const std::size_t tally_extent = 6;
const std::size_t tally_sample_count = tally_extent * (tally_extent / 2 + 1);

/**
 * @brief A slice, an image with three shifts and its transfer, with the
 * plan of their matching.
 */
class tally_call
{
public:
	/**
	 * @param score_extents The extents of the scores: (3), a score per
	 * shift, or (), one score for the three.
	 * @param marks The marks of the shifts.
	 */
	tally_call(
		const std::vector<std::size_t> &score_extents,
		const std::vector<double> &marks
	)
		: m_plan(make_plan(score_extents))
		, m_slice(make_matched_samples(tally_sample_count, 71))
		, m_image(make_matched_samples(tally_sample_count, 72))
		, m_transfer(make_matched_values(tally_sample_count, 73))
		, m_weights(tally_extent)
		, m_shifts(
			m_plan.get_shift_layout(),
			tally_extent,
			slice_likelihood_statistic::shift_index,
			1,
			slice_likelihood_statistic::mark_index,
			-std::numeric_limits<double>::infinity()
		)
	{
		const std::vector<double> radial = { 1.0, 0.5, 2.0, 1.5 };
		const std::vector<double> shifts = {
			0.0, 0.0, 1.25, -0.5, -3.0, 2.75
		};
		m_weights.set_radial_weights(radial.data(), 1);
		m_shifts.select(shifts.data(), marks.data());
	}

	/**
	 * @brief Add the score of the image, whose first shift has an element,
	 * to sums.
	 */
	void add(std::ptrdiff_t first_element, std::vector<double> &sums) const
	{
		slice_likelihood_tally<double> tally(
			m_plan, slice_likelihood_statistic::image_index
		);
		tally.add(
			m_slice.data(),
			m_image.data(),
			m_transfer.data(),
			m_weights,
			m_shifts,
			first_element,
			sums.data()
		);
	}

	/**
	 * @brief Match the image under its selected shifts.
	 *
	 * @param cross Receives the cross term of each selected shift.
	 * @return double The power.
	 */
	double match(std::vector<double> &cross) const
	{
		slice_match_kernel<double> kernel(
			tally_extent,
			get_input_core(m_plan, slice_likelihood_statistic::image_index)
		);
		cross.resize(m_shifts.get_indices().size());
		return kernel.match(
			m_slice.data(),
			m_image.data(),
			m_transfer.data(),
			m_weights,
			m_shifts.get_phases(),
			m_shifts.get_indices(),
			cross.data()
		);
	}

private:
	static slice_matching_layout_plan make_plan(
		const std::vector<std::size_t> &score_extents
	)
	{
		const std::size_t n = tally_extent;
		const std::array<operand_descriptor, 7> inputs = {{
			make_descriptor<double>(score_extents, false),
			make_descriptor<double>({ n, n / 2 + 1 }, true),
			make_descriptor<double>({ 2 * n, 2 * n, n + 1 }, true),
			make_descriptor<double>({ 3, 4 }, false),
			make_descriptor<double>({ 3, 2 }, false),
			make_descriptor<double>({ 4 }, false),
			make_descriptor<double>({ n / 2 + 1 }, false)
		}};
		const std::array<operand_descriptor, 1> outputs = {{ inputs[0] }};
		return make_matching_plan(make_span(outputs), make_span(inputs));
	}

	slice_matching_layout_plan m_plan;
	std::vector<std::complex<double>> m_slice;
	std::vector<std::complex<double>> m_image;
	std::vector<double> m_transfer;
	slice_match_weights<double> m_weights;
	shift_selection<double> m_shifts;
};

} // anonymous namespace

TEST_CASE(
	"slice_likelihood_tally should add 2 cross - power to the sum of the "
	"element of every selected shift",
	"[slice_likelihood_tally]"
)
{
	const auto minus_infinity = -std::numeric_limits<double>::infinity();
	const tally_call call({ 3 }, { 0.0, minus_infinity, 1.0 });
	std::vector<double> cross;
	const auto power = call.match(cross);
	std::vector<double> sums = { 10, 20, 30, 40 };

	call.add(1, sums);

	REQUIRE( cross.size() == 2 );
	CHECK( sums[0] == 10.0 );
	CHECK( sums[1] == 20.0 + (2.0 * cross[0] - power) );
	CHECK( sums[2] == 30.0 );
	CHECK( sums[3] == 40.0 + (2.0 * cross[1] - power) );
}

TEST_CASE(
	"slice_likelihood_tally should add the shifts of one element in their "
	"order",
	"[slice_likelihood_tally]"
)
{
	const tally_call call({}, { 0.0 });
	std::vector<double> cross;
	const auto power = call.match(cross);
	std::vector<double> sums = { 0.5 };

	call.add(0, sums);

	REQUIRE( cross.size() == 3 );
	auto expected = 0.5;
	for (const auto term : cross)
	{
		expected += 2.0 * term - power;
	}
	CHECK( sums[0] == expected );
}

TEST_CASE(
	"slice_likelihood_tally should add nothing when no shift is selected",
	"[slice_likelihood_tally]"
)
{
	const auto minus_infinity = -std::numeric_limits<double>::infinity();
	const tally_call call(
		{ 3 }, { minus_infinity, minus_infinity, minus_infinity }
	);
	std::vector<double> sums = { 10, 20, 30 };

	call.add(0, sums);

	CHECK( sums == std::vector<double>({ 10, 20, 30 }) );
}
