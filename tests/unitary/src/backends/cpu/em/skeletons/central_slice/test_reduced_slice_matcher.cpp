// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/reduced_slice_matcher.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_likelihood_statistic.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/dispatch/slice_matching_layout_plan.hpp>
#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>
#include <backends/cpu/em/skeletons/central_slice/ctf_transfer.hpp>
#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volume_set.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_extractor.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_operand_cores.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_matching_tuning.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_shell_statistic.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include "fixtures/slice_correlation_operands.hpp"
#include "fixtures/slice_matching_operands.hpp"

#include <complex>
#include <cstddef>
#include <limits>
#include <memory>
#include <tuple>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

/**
 * @brief What the matchers of the reduced slices of a case read.
 *
 * @tparam Statistic The statistic of the hypotheses.
 */
template <typename Statistic>
class reduced_matching_call
{
public:
	using matcher_type = reduced_slice_matcher<double, ctf_transfer, Statistic>;

	/**
	 * @param plan The plan of the operands of the case, laid out as the
	 * statistic states.
	 * @param last_shell The last shell of the disc of the call.
	 */
	reduced_matching_call(
		const matching_case<double> &data,
		slice_matching_layout_plan plan,
		const em::gridding_window &gridding,
		std::ptrdiff_t last_shell
	)
		: m_plan(std::move(plan))
		, m_disc(data.get_slice_extent(), last_shell)
		, m_extractor(
			gridding,
			make_matched_slice_core(data.get_slice_extent()),
			get_input_core(m_plan, Statistic::volume_index),
			get_input_core(m_plan, Statistic::transform_index)
		)
		, m_volumes(prepare_matched_volumes(data, m_extractor))
		, m_table(
			ctf_transfer::make_table(
				make_ctf_phase_coefficients(
					make_optics(), case_pixel_size, data.get_slice_extent()
				),
				get_input_core(m_plan, Statistic::transfer_index),
				m_plan.get_input_layout(Statistic::transfer_index),
				data.get_parameters().data(),
				m_disc,
				slice_matching_tuning(),
				loop_schedule()
			)
		)
	{
	}

	matcher_type make_matcher() const
	{
		return matcher_type(
			m_plan, m_extractor, *m_volumes, m_disc, m_table
		);
	}

	/**
	 * @brief The offset of each operand of the group layouts at a kept
	 * slice.
	 */
	std::vector<std::ptrdiff_t> get_kept_offsets(std::size_t kept_slice) const
	{
		joint_cursor cursor;
		m_plan.get_kept_slice_layout().seek(cursor, kept_slice);
		const auto offsets = cursor.get_offsets();
		return std::vector<std::ptrdiff_t>(offsets.begin(), offsets.end());
	}

	std::size_t get_reduced_count() const
	{
		return m_plan.get_reduced_slice_layout().compute_element_count();
	}

	/**
	 * @brief Sums of a kept slice, all of them 0.
	 */
	std::vector<double> make_sums() const
	{
		return std::vector<double>(
			m_plan.get_element_layout().compute_element_count() *
			m_plan.get_element_size()
		);
	}

private:
	slice_matching_layout_plan m_plan;
	slice_disc m_disc;
	slice_extractor<double> m_extractor;
	std::shared_ptr<const prepared_slice_volume_set<double>> m_volumes;
	ctf_transfer::table_type<double> m_table;
};

using scored_call = reduced_matching_call<slice_likelihood_statistic>;

std::tuple<
	const double*,
	const std::complex<double>*,
	const std::complex<double>*,
	const double*,
	const double*,
	const double*,
	const double*
> make_scored_inputs(const matching_case<double> &data)
{
	return std::make_tuple(
		data.get_scores().data(),
		data.get_images().data(),
		data.get_volumes().data(),
		data.get_transforms().data(),
		data.get_shifts().data(),
		data.get_parameters().data(),
		data.get_radial().data()
	);
}

} // anonymous namespace

TEST_CASE(
	"reduced_slice_matcher should add to the sums of a kept slice what "
	"every image matches against the slices it extracts",
	"[reduced_slice_matcher]"
)
{
	const auto n = GENERATE(std::size_t(6), std::size_t(7));
	const auto gridding = em::gridding_window::linear();
	// The scores are laid out (particle, orientation, shift), with a kept
	// slice per particle and orientation.
	const auto data = make_tilt_case<double>(n, 2 * n, 71);
	const scored_call call(
		data, make_matching_plan(data), gridding, widest_shell_of(data)
	);
	const auto inputs = make_scored_inputs(data);
	auto matcher = call.make_matcher();
	const auto reference = reference_scores(data, gridding);
	const auto &scores = data.get_scores();
	INFO( "n = " << n );

	for (std::size_t kept_slice = 0; kept_slice < 4; ++kept_slice)
	{
		const auto kept = call.get_kept_offsets(kept_slice);
		auto sums = call.make_sums();

		REQUIRE( matcher.may_match(make_span(kept), inputs) );
		for (std::size_t slice = 0; slice < call.get_reduced_count(); ++slice)
		{
			REQUIRE(
				matcher.extract(
					make_span(kept), slice, inputs, loop_schedule()
				)
			);
			matcher.match_images(inputs, sums.data());
		}

		const std::vector<double> expected = {
			reference[2 * kept_slice] - scores[2 * kept_slice],
			reference[2 * kept_slice + 1] - scores[2 * kept_slice + 1]
		};
		check_scores_close(sums, expected, 1e-10);
	}
}

TEST_CASE(
	"reduced_slice_matcher should match an image against the slice "
	"another matcher extracted",
	"[reduced_slice_matcher]"
)
{
	const auto gridding = em::gridding_window::linear();
	// The batch axes are (image, transform, shift), with a kept slice per
	// transform.
	const auto data = make_local_case<double>(7, 14, 72);
	const scored_call call(
		data, make_matching_plan(data), gridding, widest_shell_of(data)
	);
	const auto inputs = make_scored_inputs(data);
	const auto kept = call.get_kept_offsets(1);
	auto extracting = call.make_matcher();
	REQUIRE(
		extracting.extract(make_span(kept), 0, inputs, loop_schedule())
	);
	auto expected = call.make_sums();
	extracting.match_images(inputs, expected.data());

	auto matcher = call.make_matcher();
	auto sums = call.make_sums();
	matcher.match_image(extracting, 0, inputs, sums.data());
	matcher.match_image(extracting, 1, inputs, sums.data());

	CHECK( sums == expected );
	CHECK( sums[0] != 0.0 );
	CHECK( sums[3] != 0.0 );
}

TEST_CASE(
	"reduced_slice_matcher should not extract a reduced slice whose "
	"every hypothesis is skipped",
	"[reduced_slice_matcher]"
)
{
	const std::size_t n = 6;
	// The weights are laid out (particle, orientation, shift) and the
	// reduced slices (particle, tilt, orientation).
	auto weighted = make_tilt_case<double>(n, 2 * n, 73);
	weighted.get_scores()[2] = 0.0;
	weighted.get_scores()[3] = -0.0;
	const auto &data = weighted;
	const correlation_operands<double> operands(data, {});
	const reduced_matching_call<slice_shell_statistic> call(
		data,
		make_correlation_plan(
			make_span(operands.get_output_descriptors()),
			make_span(operands.get_input_descriptors())
		),
		em::gridding_window::linear(),
		widest_shell_of(data)
	);
	const std::vector<double> accumulator(n / 2 + 1);
	const auto inputs = std::make_tuple(
		accumulator.data(),
		accumulator.data(),
		data.get_images().data(),
		data.get_volumes().data(),
		data.get_transforms().data(),
		data.get_shifts().data(),
		data.get_parameters().data(),
		data.get_scores().data(),
		data.get_radial().data()
	);
	const auto kept = call.get_kept_offsets(0);
	auto matcher = call.make_matcher();

	REQUIRE( call.get_reduced_count() == 12 );
	CHECK( matcher.may_match(make_span(kept), inputs) );
	for (std::size_t slice = 0; slice < 12; ++slice)
	{
		INFO( "slice " << slice );
		const auto is_skipped = slice == 1 || slice == 3 || slice == 5;
		CHECK(
			matcher.extract(
				make_span(kept), slice, inputs, loop_schedule()
			) != is_skipped
		);
	}
}

TEST_CASE(
	"reduced_slice_matcher should tell when no reduced slice of a kept "
	"slice has an image to match",
	"[reduced_slice_matcher]"
)
{
	const auto minus_infinity = -std::numeric_limits<double>::infinity();
	const auto gridding = em::gridding_window::linear();
	// The scores are laid out (image, transform, shift), with a kept
	// slice per transform.
	auto data = make_local_case<double>(6, 12, 74);
	auto &scores = data.get_scores();
	for (std::size_t image = 0; image < 2; ++image)
	{
		scores[(image * 3 + 1) * 2] = minus_infinity;
		scores[(image * 3 + 1) * 2 + 1] = minus_infinity;
	}
	scores[0] = minus_infinity;
	const auto inputs = make_scored_inputs(data);

	SECTION( "every score of the kept slice is minus infinity" )
	{
		const scored_call call(
			data, make_matching_plan(data), gridding, widest_shell_of(data)
		);
		auto matcher = call.make_matcher();
		const auto first = call.get_kept_offsets(0);
		const auto second = call.get_kept_offsets(1);
		const auto third = call.get_kept_offsets(2);

		CHECK( matcher.may_match(make_span(first), inputs) );
		CHECK_FALSE( matcher.may_match(make_span(second), inputs) );
		CHECK( matcher.may_match(make_span(third), inputs) );
	}

	SECTION( "the disc is empty" )
	{
		const scored_call call(data, make_matching_plan(data), gridding, -1);
		auto matcher = call.make_matcher();
		const auto kept = call.get_kept_offsets(0);

		CHECK_FALSE( matcher.may_match(make_span(kept), inputs) );
	}
}
