// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_image_matcher.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_likelihood_statistic.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/dispatch/slice_matching_layout_plan.hpp>
#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>
#include <backends/cpu/em/skeletons/central_slice/ctf_transfer.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_extractor.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_operand_cores.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_matching_tuning.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include "fixtures/slice_matching_operands.hpp"

#include <algorithm>
#include <complex>
#include <cstddef>
#include <limits>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

using matcher_type =
	slice_image_matcher<double, ctf_transfer, slice_likelihood_statistic>;

const std::size_t matcher_image_count = 2;
const std::size_t matcher_shift_count = 2;

/**
 * @brief Matches the images of a local case against the slice of one of
 * its transforms.
 *
 * The scores of the case have the batch axes (image, transform, shift).
 * The sums of a transform are laid out (image, shift).
 */
class matcher_call
{
public:
	matcher_call(
		const matching_case<double> &data,
		const em::gridding_window &gridding,
		std::size_t transform
	)
		: m_data(&data)
		, m_plan(make_matching_plan(data))
		, m_disc(data.get_slice_extent(), widest_shell_of(data))
		, m_table(
			ctf_transfer::make_table(
				make_ctf_phase_coefficients(
					make_optics(), case_pixel_size, data.get_slice_extent()
				),
				get_input_core(
					m_plan, slice_likelihood_statistic::transfer_index
				),
				m_plan.get_input_layout(
					slice_likelihood_statistic::transfer_index
				),
				data.get_parameters().data(),
				m_disc,
				slice_matching_tuning(),
				loop_schedule()
			)
		)
		, m_transform(transform)
		, m_slice(
			data.get_slice_extent() * (data.get_slice_extent() / 2 + 1)
		)
	{
		joint_cursor cursor;
		m_plan.get_kept_slice_layout().seek(cursor, transform);
		const auto offsets = cursor.get_offsets();
		m_offsets.assign(offsets.begin(), offsets.end());

		const slice_extractor<double> extractor(
			gridding,
			make_matched_slice_core(data.get_slice_extent()),
			get_input_core(m_plan, slice_likelihood_statistic::volume_index),
			get_input_core(m_plan, slice_likelihood_statistic::transform_index)
		);
		const double unit_weight = 1.0;
		extractor.extract(
			loop_schedule(),
			m_slice.data(),
			prepare_matched_volume(
				data.get_volumes().data() +
					m_offsets[slice_likelihood_statistic::volume_index],
				data.get_volume_extent(),
				extractor
			),
			data.get_transforms().data() +
				m_offsets[slice_likelihood_statistic::transform_index],
			&unit_weight,
			0,
			m_disc
		);
	}

	matcher_type make_matcher() const
	{
		return matcher_type(m_plan, m_table);
	}

	void match(
		matcher_type &matcher,
		std::size_t image,
		std::vector<double> &sums
	) const
	{
		matcher.match(
			m_slice.data(),
			make_span(m_offsets),
			image,
			make_inputs(),
			sums.data()
		);
	}

	bool has_live_shift(matcher_type &matcher, std::size_t image) const
	{
		return matcher.has_live_shift(
			make_span(m_offsets), image, make_inputs()
		);
	}

	/**
	 * @brief The sums the contract states for the transform, where the
	 * score is not minus infinity, and 0 elsewhere.
	 */
	std::vector<double> expected_sums(
		const em::gridding_window &gridding
	) const
	{
		const auto &scores = m_data->get_scores();
		const auto reference = reference_scores(*m_data, gridding);
		std::vector<double> result;
		for (std::size_t image = 0; image < matcher_image_count; ++image)
		{
			for (std::size_t shift = 0; shift < matcher_shift_count; ++shift)
			{
				const auto position =
					(image * 3 + m_transform) * matcher_shift_count + shift;
				const auto is_masked =
					scores[position] ==
					-std::numeric_limits<double>::infinity();
				result.push_back(
					is_masked ? 0.0 : reference[position] - scores[position]
				);
			}
		}
		return result;
	}

private:
	std::tuple<
		const double*,
		const std::complex<double>*,
		const std::complex<double>*,
		const double*,
		const double*,
		const double*,
		const double*
	> make_inputs() const
	{
		return std::make_tuple(
			m_data->get_scores().data(),
			m_data->get_images().data(),
			m_data->get_volumes().data(),
			m_data->get_transforms().data(),
			m_data->get_shifts().data(),
			m_data->get_parameters().data(),
			m_data->get_radial().data()
		);
	}

	const matching_case<double> *m_data;
	slice_matching_layout_plan m_plan;
	slice_disc m_disc;
	ctf_transfer::table_type<double> m_table;
	std::size_t m_transform;
	std::vector<std::complex<double>> m_slice;
	std::vector<std::ptrdiff_t> m_offsets;
};

std::vector<double> make_sums()
{
	return std::vector<double>(matcher_image_count * matcher_shift_count);
}

} // anonymous namespace

TEST_CASE(
	"slice_image_matcher should add 2 cross - power to the sum of every "
	"shift of an image",
	"[slice_image_matcher]"
)
{
	const auto gridding = em::gridding_window::linear();
	const auto data = make_local_case<double>(7, 14, 61);
	const matcher_call call(data, gridding, 1);
	auto matcher = call.make_matcher();
	auto sums = make_sums();

	call.match(matcher, 0, sums);
	call.match(matcher, 1, sums);

	check_scores_close(sums, call.expected_sums(gridding), 1e-10);
}

TEST_CASE(
	"slice_image_matcher should add to what the sums hold",
	"[slice_image_matcher]"
)
{
	const auto gridding = em::gridding_window::linear();
	const auto data = make_local_case<double>(6, 12, 62);
	const matcher_call call(data, gridding, 2);
	auto matcher = call.make_matcher();
	auto sums = make_sums();
	sums[1] = 4.0;
	sums[2] = -8.0;

	call.match(matcher, 1, sums);
	call.match(matcher, 1, sums);

	const auto expected = call.expected_sums(gridding);
	CHECK( sums[0] == 0.0 );
	CHECK( sums[1] == 4.0 );
	check_scores_close(
		std::vector<double>({ sums[2], sums[3] }),
		std::vector<double>({ -8.0 + 2.0 * expected[2], 2.0 * expected[3] }),
		1e-10
	);
}

TEST_CASE(
	"slice_image_matcher should skip the shifts whose score is minus "
	"infinity",
	"[slice_image_matcher]"
)
{
	const auto minus_infinity = -std::numeric_limits<double>::infinity();
	const auto not_a_number = std::numeric_limits<double>::quiet_NaN();
	const auto gridding = em::gridding_window::linear();
	auto data = make_local_case<double>(6, 12, 63);
	// The scores are laid out (image, transform, shift).
	auto &scores = data.get_scores();

	SECTION( "one shift of an image" )
	{
		scores[(0 * 3 + 1) * 2 + 1] = minus_infinity;
		const matcher_call call(data, gridding, 1);
		auto matcher = call.make_matcher();
		auto sums = make_sums();

		call.match(matcher, 0, sums);
		call.match(matcher, 1, sums);

		CHECK( sums[1] == 0.0 );
		check_scores_close(sums, call.expected_sums(gridding), 1e-10);
	}

	SECTION( "every shift of an image whose samples are NaN" )
	{
		scores[(1 * 3 + 1) * 2] = minus_infinity;
		scores[(1 * 3 + 1) * 2 + 1] = minus_infinity;
		auto &images = data.get_images();
		std::fill(
			images.begin() + 6 * 4,
			images.end(),
			std::complex<double>(not_a_number, not_a_number)
		);
		const matcher_call call(data, gridding, 1);
		auto matcher = call.make_matcher();
		auto sums = make_sums();

		call.match(matcher, 0, sums);
		call.match(matcher, 1, sums);

		CHECK( sums[2] == 0.0 );
		CHECK( sums[3] == 0.0 );
		CHECK( sums[0] != 0.0 );
		CHECK( sums[0] == sums[0] );
		CHECK( sums[1] == sums[1] );
	}
}

TEST_CASE(
	"slice_image_matcher should tell whether an image has a shift whose "
	"score is not minus infinity",
	"[slice_image_matcher]"
)
{
	const auto minus_infinity = -std::numeric_limits<double>::infinity();
	auto data = make_local_case<double>(6, 12, 65);
	// The scores are laid out (image, transform, shift).
	auto &scores = data.get_scores();
	scores[(0 * 3 + 1) * 2] = minus_infinity;
	scores[(1 * 3 + 1) * 2] = minus_infinity;
	scores[(1 * 3 + 1) * 2 + 1] = minus_infinity;
	const matcher_call call(data, em::gridding_window::linear(), 1);
	auto matcher = call.make_matcher();

	CHECK( call.has_live_shift(matcher, 0) );
	CHECK_FALSE( call.has_live_shift(matcher, 1) );
}

TEST_CASE(
	"slice_image_matcher should give the same sums to an image whatever "
	"it matched before",
	"[slice_image_matcher]"
)
{
	const auto gridding = em::gridding_window::linear();
	const auto data = make_local_case<double>(7, 14, 64);
	const matcher_call call(data, gridding, 0);
	auto fresh = call.make_matcher();
	auto expected = make_sums();
	call.match(fresh, 1, expected);

	auto matcher = call.make_matcher();
	auto scratch = make_sums();
	call.match(matcher, 1, scratch);
	call.match(matcher, 0, scratch);
	auto sums = make_sums();
	call.match(matcher, 1, sums);

	CHECK( sums == expected );
}
