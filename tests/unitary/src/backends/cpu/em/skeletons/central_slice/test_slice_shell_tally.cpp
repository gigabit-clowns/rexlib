// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_shell_tally.hpp>

#include <backends/cpu/em/skeletons/central_slice/shift_selection.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_correlation_kernel.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_match_weights.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_operand_cores.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_shell_statistic.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/slice_matching_layout_plan.hpp>
#include <rexlib/core/span.hpp>

#include "fixtures/slice_correlation_operands.hpp"

#include <array>
#include <complex>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

const std::size_t tally_extent = 6;
const std::size_t tally_shell_count = tally_extent / 2 + 1;
const std::size_t tally_sample_count = tally_extent * tally_shell_count;

std::vector<std::size_t> with_core(
	std::vector<std::size_t> batch,
	const std::vector<std::size_t> &core
)
{
	batch.insert(batch.end(), core.begin(), core.end());
	return batch;
}

/**
 * @brief A slice, an image with a run of weighted shifts and its
 * transfer, with the plan of their correlation.
 */
class shell_tally_call
{
public:
	/**
	 * @param sum_batch The batch extents of the accumulators.
	 * @param shift_batch The batch extents of the shifts and of their
	 * weights.
	 * @param shift_weights The weight of each shift.
	 */
	shell_tally_call(
		const std::vector<std::size_t> &sum_batch,
		const std::vector<std::size_t> &shift_batch,
		const std::vector<double> &shift_weights
	)
		: m_plan(make_plan(sum_batch, shift_batch))
		, m_slice(make_matched_samples(tally_sample_count, 71))
		, m_image(make_matched_samples(tally_sample_count, 72))
		, m_transfer(make_matched_values(tally_sample_count, 73))
		, m_weights(tally_extent)
		, m_shifts(
			m_plan.get_shift_layout(),
			tally_extent,
			slice_shell_statistic::shift_index,
			1,
			slice_shell_statistic::mark_index,
			0.0
		)
	{
		const std::vector<double> radial = { 1.0, 0.5, 2.0, 1.5 };
		const auto shifts =
			make_matched_values(2 * shift_weights.size(), 74);
		m_weights.set_radial_weights(radial.data(), 1);
		m_shifts.select(shifts.data(), shift_weights.data());
	}

	/**
	 * @brief Add the shell sums of the image, whose first shift has an
	 * element, to sums.
	 */
	void add(std::ptrdiff_t first_element, std::vector<double> &sums) const
	{
		slice_shell_tally<double> tally(
			m_plan, slice_shell_statistic::image_index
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
	 * @brief Correlate the image under some shifts of its run, adding to
	 * the sums of an element.
	 *
	 * @param listed The shifts.
	 * @param listed_weights The weight of each of those shifts.
	 * @param element The element.
	 * @param sums The sums of every element.
	 */
	void correlate(
		const std::vector<std::size_t> &listed,
		const std::vector<double> &listed_weights,
		std::size_t element,
		std::vector<double> &sums
	) const
	{
		slice_correlation_kernel<double> kernel(
			tally_extent,
			get_input_core(m_plan, slice_shell_statistic::image_index)
		);
		auto *cross = sums.data() + element * 2 * tally_shell_count;
		kernel.correlate(
			m_slice.data(),
			m_image.data(),
			m_transfer.data(),
			m_weights,
			m_shifts.get_phases(),
			make_span(listed),
			make_span(listed_weights),
			cross,
			cross + tally_shell_count
		);
	}

private:
	static slice_matching_layout_plan make_plan(
		const std::vector<std::size_t> &sum_batch,
		const std::vector<std::size_t> &shift_batch
	)
	{
		const std::size_t n = tally_extent;
		const auto h = tally_shell_count;
		const std::array<operand_descriptor, 9> inputs = {{
			make_descriptor<double>(with_core(sum_batch, { h }), false),
			make_descriptor<double>(with_core(sum_batch, { h }), false),
			make_descriptor<double>({ n, h }, true),
			make_descriptor<double>({ 2 * n, 2 * n, n + 1 }, true),
			make_descriptor<double>({ 3, 4 }, false),
			make_descriptor<double>(with_core(shift_batch, { 2 }), false),
			make_descriptor<double>({ 4 }, false),
			make_descriptor<double>(shift_batch, false),
			make_descriptor<double>({ h }, false)
		}};
		const std::array<operand_descriptor, 2> outputs = {{
			inputs[0], inputs[1]
		}};
		return make_correlation_plan(make_span(outputs), make_span(inputs));
	}

	slice_matching_layout_plan m_plan;
	std::vector<std::complex<double>> m_slice;
	std::vector<std::complex<double>> m_image;
	std::vector<double> m_transfer;
	slice_match_weights<double> m_weights;
	shift_selection<double> m_shifts;
};

/**
 * @brief Sums of some elements that each hold a different value.
 */
std::vector<double> make_sums(std::size_t element_count)
{
	std::vector<double> result(element_count * 2 * tally_shell_count);
	for (std::size_t place = 0; place < result.size(); ++place)
	{
		result[place] = 10.0 + static_cast<double>(place);
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"slice_shell_tally should add the shell sums of every selected shift "
	"to the element of that shift",
	"[slice_shell_tally]"
)
{
	const shell_tally_call call({ 3 }, { 3 }, { 0.5, 0.0, -2.0 });
	auto expected = make_sums(4);
	call.correlate({ 0 }, { 0.5 }, 1, expected);
	call.correlate({ 2 }, { -2.0 }, 3, expected);
	auto sums = make_sums(4);

	call.add(1, sums);

	CHECK( sums == expected );
	CHECK( sums != make_sums(4) );
}

TEST_CASE(
	"slice_shell_tally should correlate the selected shifts of one "
	"element together",
	"[slice_shell_tally]"
)
{
	const shell_tally_call call({}, { 3 }, { 0.5, 0.0, -2.0 });
	auto expected = make_sums(1);
	call.correlate({ 0, 2 }, { 0.5, -2.0 }, 0, expected);
	auto sums = make_sums(1);

	call.add(0, sums);

	CHECK( sums == expected );
}

TEST_CASE(
	"slice_shell_tally should gather the shifts of an element from "
	"anywhere in the run",
	"[slice_shell_tally]"
)
{
	// The shifts have the batch axes (2, 3) and the accumulators keep the
	// second one, so the shifts b and 3 + b add to the element b.
	const shell_tally_call call(
		{ 3 }, { 2, 3 }, { 0.5, 1.5, 0.0, -2.0, 0.0, 0.25 }
	);
	auto expected = make_sums(3);
	call.correlate({ 0, 3 }, { 0.5, -2.0 }, 0, expected);
	call.correlate({ 1 }, { 1.5 }, 1, expected);
	call.correlate({ 5 }, { 0.25 }, 2, expected);
	auto sums = make_sums(3);

	call.add(0, sums);

	CHECK( sums == expected );
}

TEST_CASE(
	"slice_shell_tally should add nothing when no shift is selected",
	"[slice_shell_tally]"
)
{
	const shell_tally_call call({ 3 }, { 3 }, { 0.0, 0.0, 0.0 });
	auto sums = make_sums(3);

	call.add(0, sums);

	CHECK( sums == make_sums(3) );
}
