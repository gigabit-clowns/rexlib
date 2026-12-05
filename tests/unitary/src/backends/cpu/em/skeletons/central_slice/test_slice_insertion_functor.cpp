// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_insertion_functor.hpp>

#include <backends/cpu/em/programs/reconstruction/insert_ctf_slices/ctf_weight.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/programs/reconstruction/insert_weighted_slices/spectrum_weight.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/programs/reconstruction/insert_slices/unit_weight.hpp>
#include <backends/cpu/hardware/functor_program.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_insertion_layout_plan.hpp> // editorconfig-checker-disable-line

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/meta/type_list.hpp>

#include "../../../hardware/mock/serial_pool.hpp"
#include "fixtures/slice_insertion_cases.hpp"

#include <algorithm>
#include <array>
#include <complex>
#include <cstddef>
#include <type_traits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

/**
 * @brief The number of trailing core axes of each input of a variant.
 */
std::vector<std::size_t> core_ranks_of(insertion_variant variant)
{
	switch (variant)
	{
	case insertion_variant::weighted:
		return { 3, 3, 2, 2, 2, 1 };
	case insertion_variant::ctf:
		return { 3, 3, 2, 2, 1, 1 };
	case insertion_variant::plain:
		break;
	}
	return { 3, 3, 2, 2, 1 };
}

/**
 * @brief Run a functor over the operands of a case.
 */
template <typename SampleWeight, typename T>
insertion_result<T> run_functor(
	const insertion_case<T> &data,
	const em::gridding_window &window,
	const typename SampleWeight::parameters_type &parameters,
	const slice_insertion_tuning &tuning,
	thread_pool &pool
)
{
	const insertion_operands<T> operands(data, false);
	const auto ranks = core_ranks_of(data.get_variant());
	slice_insertion_layout_plan plan(
		make_span(operands.get_output_descriptors()),
		make_span(operands.get_input_descriptors()),
		make_span(ranks),
		SampleWeight::transform_index,
		span<const std::size_t>()
	);
	using functor_type = slice_insertion_functor<T, SampleWeight>;
	functor_type functor(std::move(plan), window, parameters, tuning);

	// The radial weights come last among the inputs, after the two
	// accumulators, the slices and the real inputs of the policy.
	using inputs = type_list_cat_t<
		type_list<std::complex<T>, T, std::complex<T>>,
		typename repeated_type_list<T, SampleWeight::radial_index - 2>::type
	>;
	const auto program = make_functor_program(
		std::move(functor),
		type_list<std::complex<T>, T>(),
		inputs()
	);
	return operands.execute(*program, pool);
}

/**
 * @brief The parameters of a policy over slices of an extent.
 */
template <typename SampleWeight>
typename SampleWeight::parameters_type parameters_of(std::size_t)
{
	return typename SampleWeight::parameters_type();
}

template <>
ctf_weight::parameters_type parameters_of<ctf_weight>(std::size_t extent)
{
	return ctf_weight::parameters_type(make_optics(), case_pixel_size, extent);
}

/**
 * @brief Insert the images of a table one after another, each at every
 * transform.
 *
 * Every image has one slice per transform, so no slices are summed.
 */
template <typename SampleWeight, typename T>
insertion_result<T> insert_by_image(
	const insertion_case<T> &table,
	const em::gridding_window &window
)
{
	const auto n = table.get_slice_extent();
	const auto h = n / 2 + 1;
	const auto big = table.get_volume_extent();
	const auto variant = table.get_variant();
	const auto extra_size = variant == insertion_variant::ctf ? 4 : n * h;
	const auto image_count = table.get_slices().size() / (n * h);

	insertion_result<T> result(table.get_numerator(), table.get_denominator());
	for (std::size_t image = 0; image < image_count; ++image)
	{
		insertion_case<T> data(
			variant,
			case_extents(
				{ big, big, big / 2 + 1 },
				{ n, h },
				table.get_extents().get_transforms(),
				{ h },
				variant == insertion_variant::ctf
					? std::vector<std::size_t>{ 4 }
					: std::vector<std::size_t>{ n, h }
			),
			0
		);
		data.get_numerator() = result.get_numerator();
		data.get_denominator() = result.get_denominator();
		data.get_transforms() = table.get_transforms();
		const auto first_sample =
			static_cast<std::ptrdiff_t>(image * n * h);
		const auto first_shell = static_cast<std::ptrdiff_t>(image * h);
		const auto first_extra =
			static_cast<std::ptrdiff_t>(image * extra_size);
		std::copy_n(
			table.get_slices().begin() + first_sample,
			n * h,
			data.get_slices().begin()
		);
		std::copy_n(
			table.get_radial().begin() + first_shell,
			h,
			data.get_radial().begin()
		);
		if (variant != insertion_variant::plain)
		{
			std::copy_n(
				table.get_extra().begin() + first_extra,
				extra_size,
				data.get_extra().begin()
			);
		}

		result = run_functor<SampleWeight>(
			data,
			window,
			parameters_of<SampleWeight>(n),
			slice_insertion_tuning(),
			*get_serial_pool()
		);
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"slice_insertion_functor should insert as the contract states",
	"[slice_insertion_functor]"
)
{
	const auto sizes = GENERATE(size_pair(6, 12), size_pair(5, 7));
	const auto window = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(1.5, 6.0)
	);
	INFO(
		"n = " << sizes.get_slice() << ", N = " << sizes.get_volume()
		<< ", window " << window.get_profile()
	);
	const auto data = make_batch<double>(
		insertion_variant::plain, sizes.get_slice(), sizes.get_volume(), 21
	);

	check_close(
		run_functor<unit_weight>(
			data,
			window,
			unit_weight::parameters_type(),
			slice_insertion_tuning(),
			*get_serial_pool()
		),
		reference(data, window),
		tolerance_for(window)
	);
}

TEST_CASE(
	"slice_insertion_functor should give the same bits whatever the tiles",
	"[slice_insertion_functor]"
)
{
	const auto data = make_batch<float>(insertion_variant::weighted, 8, 16, 24);
	const auto window = em::gridding_window::linear();
	thread_pool threads(3);
	const spectrum_weight::parameters_type parameters;

	const auto expected = run_functor<spectrum_weight>(
		data, window, parameters, slice_insertion_tuning(), *get_serial_pool()
	);

	const auto budget = GENERATE(std::size_t(1), std::size_t(1) << 30);
	const auto result = run_functor<spectrum_weight>(
		data,
		window,
		parameters,
		slice_insertion_tuning(
			budget, 8, slice_insertion_tuning().get_sum_byte_budget()
		),
		threads
	);

	CHECK( identical(result, expected) );
}

TEMPLATE_TEST_CASE(
	"slice_insertion_functor should insert the images that share a "
	"transform as it inserts them one by one",
	"[slice_insertion_functor]",
	unit_weight,
	spectrum_weight,
	ctf_weight
)
{
	const auto sizes = GENERATE(size_pair(6, 12), size_pair(5, 7));
	const auto window = GENERATE(
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(1.5, 6.0)
	);
	INFO(
		"n = " << sizes.get_slice() << ", N = " << sizes.get_volume()
		<< ", window " << window.get_profile()
	);
	const auto variant =
		std::is_same<TestType, unit_weight>::value
			? insertion_variant::plain
			: std::is_same<TestType, spectrum_weight>::value
				? insertion_variant::weighted
				: insertion_variant::ctf;
	const auto data = make_table<double>(
		variant, sizes.get_slice(), sizes.get_volume(), 31
	);

	check_close(
		run_functor<TestType>(
			data,
			window,
			parameters_of<TestType>(sizes.get_slice()),
			slice_insertion_tuning(),
			*get_serial_pool()
		),
		insert_by_image<TestType>(data, window),
		1e-11
	);
}

TEST_CASE(
	"slice_insertion_functor should give the same bits whatever the "
	"threads and the runs of summed slices",
	"[slice_insertion_functor]"
)
{
	const auto data = make_table<float>(insertion_variant::weighted, 8, 16, 37);
	const auto window = em::gridding_window::linear();
	thread_pool threads(3);
	const spectrum_weight::parameters_type parameters;
	const slice_insertion_tuning defaults;

	const auto expected = run_functor<spectrum_weight>(
		data, window, parameters, defaults, *get_serial_pool()
	);

	// A budget of one byte sums one transform at a time.
	const auto sum_budget = GENERATE(std::size_t(1), std::size_t(1) << 30);
	const auto result = run_functor<spectrum_weight>(
		data,
		window,
		parameters,
		slice_insertion_tuning(
			defaults.get_tile_byte_budget(),
			defaults.get_tiles_per_thread(),
			sum_budget
		),
		threads
	);

	CHECK( identical(result, expected) );
}

TEST_CASE(
	"slice_insertion_functor should sum the images of every accumulator "
	"apart",
	"[slice_insertion_functor]"
)
{
	const std::size_t n = 6;
	const std::size_t big = 12;
	const std::size_t h = n / 2 + 1;
	const std::size_t volume_size = big * big * (big / 2 + 1);
	const auto window = em::gridding_window::linear();
	const unit_weight::parameters_type parameters;
	const slice_insertion_tuning defaults;
	// A frame (2, 3, 2): two images at three transforms into two volumes.
	const insertion_case<float> data(
		insertion_variant::plain,
		case_extents(
			{ 2, big, big, big / 2 + 1 },
			{ 2, 1, 1, n, h },
			{ 3, 1, 3, 4 },
			{ 2, 1, 1, h },
			{}
		),
		41
	);

	const auto sum_budget = GENERATE(std::size_t(1), std::size_t(1) << 30);
	thread_pool threads(3);
	const auto result = run_functor<unit_weight>(
		data,
		window,
		parameters,
		slice_insertion_tuning(
			defaults.get_tile_byte_budget(),
			defaults.get_tiles_per_thread(),
			sum_budget
		),
		threads
	);

	for (std::size_t volume = 0; volume < 2; ++volume)
	{
		const auto first =
			static_cast<std::ptrdiff_t>(volume * volume_size);
		auto single = make_table<float>(insertion_variant::plain, n, big, 0);
		std::copy_n(
			data.get_numerator().begin() + first,
			volume_size,
			single.get_numerator().begin()
		);
		std::copy_n(
			data.get_denominator().begin() + first,
			volume_size,
			single.get_denominator().begin()
		);
		single.get_slices() = data.get_slices();
		single.get_transforms() = data.get_transforms();
		single.get_radial() = data.get_radial();
		const auto expected = run_functor<unit_weight>(
			single, window, parameters, defaults, *get_serial_pool()
		);

		INFO( "volume " << volume );
		CHECK(
			std::equal(
				expected.get_numerator().begin(),
				expected.get_numerator().end(),
				result.get_numerator().begin() + first
			)
		);
		CHECK(
			std::equal(
				expected.get_denominator().begin(),
				expected.get_denominator().end(),
				result.get_denominator().begin() + first
			)
		);
	}
}
