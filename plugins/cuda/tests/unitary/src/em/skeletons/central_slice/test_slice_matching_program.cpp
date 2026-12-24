// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "slice_matching_test_support.hpp"

#include <em/skeletons/central_slice/prepared_volumes.hpp>
#include <em/skeletons/central_slice/slice_likelihood_statistic.hpp>
#include <em/skeletons/central_slice/slice_matching_program_builder.hpp>

#include "../../../hardware/test_driver.hpp"

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_wait.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/functional/alignment.hpp>
#include <rexlib/em/functional/projection.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <vector>

using namespace rexlib;

namespace
{

using namespace cuda::matching_test;

/// A matching: the batches of its operands and its extents.
struct matching_shape
{
	/// The batch of the scores to add to, which is that of the scores.
	shape_type priors;
	shape_type images;
	shape_type transforms;
	shape_type shifts;
	/// The extent n of the images.
	std::size_t slice_extent;
	/// The extent N of the volume.
	std::size_t volume_extent;
};

/**
 * @brief Make the inputs of a matching in device memory, in the order of
 * the operation.
 *
 * The scores to add to of a third of the blocks along their last axis are
 * minus infinity, and one in five of the rest: with a score per
 * hypothesis, an image then keeps orientations another does not, so that
 * the slices and the lists of a run differ from those of another.
 */
std::vector<array> make_inputs(
	const matching_shape &shape,
	numerical_type type,
	const execution_context &context
)
{
	const auto complex_type = type == numerical_type::float32
		? numerical_type::complex_float32
		: numerical_type::complex_float64;
	const auto n = shape.slice_extent;
	const auto N = shape.volume_extent;
	const auto as_drawn = [] (std::size_t, double value) { return value; };
	const auto block = shape.priors.empty() ? 1 : shape.priors.back();
	std::mt19937 generator(7);
	std::vector<array> inputs;
	inputs.push_back(
		make_operand(
			shape.priors, type, generator, context,
			[block] (std::size_t index, double value)
			{
				const auto mixed =
					static_cast<std::uint32_t>(index / block) * 2654435761U;
				return (mixed >> 16) % 3 == 1 || index % 5 == 3
					? -std::numeric_limits<double>::infinity()
					: value;
			}
		)
	);
	inputs.push_back(
		make_operand(
			concatenate(shape.images, { n, n / 2 + 1 }),
			complex_type, generator, context, as_drawn
		)
	);
	inputs.push_back(
		make_operand(
			{ N, N, N / 2 + 1 }, complex_type, generator, context, as_drawn
		)
	);
	inputs.push_back(
		make_operand(
			concatenate(shape.transforms, { 3, 4 }),
			type, generator, context,
			[] (std::size_t, double value) { return 1.2 * value; }
		)
	);
	inputs.push_back(
		make_operand(
			concatenate(shape.shifts, { 2 }),
			type, generator, context,
			[] (std::size_t, double value) { return 3.0 * value; }
		)
	);
	// The defoci, the angle and the phase shift of every image.
	inputs.push_back(
		make_operand(
			{ 4 }, type, generator, context,
			[] (std::size_t index, double value)
			{
				return index < 2 ? 17500.0 + 12500.0 * value : 0.2 * value;
			}
		)
	);
	inputs.push_back(
		make_operand(
			{ n / 2 + 1 }, type, generator, context,
			[] (std::size_t, double value) { return 1.25 + value; }
		)
	);
	return inputs;
}

/// The program of match_ctf_slices_likelihood for some operands, cut by the
/// limits given instead of those of the configuration.
made_program make_program(
	const std::vector<array> &inputs,
	const em::gridding_window &window,
	const cuda::slice_matching_limits &limits,
	const execution_context &context
)
{
	const std::array<std::size_t, 7> core_ranks = {{ 0, 2, 3, 2, 1, 1, 1 }};
	return cuda::matching_test::make_program(
		inputs,
		make_span(core_ranks),
		make_statistic<cuda::slice_likelihood_statistic>(),
		window,
		limits,
		context
	);
}

/// The scores of the operation itself.
std::vector<unsigned char> match(
	const std::vector<array> &inputs,
	const em::gridding_window &window,
	const execution_context &context
)
{
	return read_bits(
		em::match_ctf_slices_likelihood(
			inputs[0], inputs[1], inputs[2], inputs[3], inputs[4],
			inputs[5], inputs[6], window, make_optics(), pixel_size, context
		),
		context
	);
}

/// How far the scores of a type may lie when their sums are kept across
/// runs, which adds them in double in another order.
double get_sum_tolerance(numerical_type type) noexcept
{
	return type == numerical_type::float32 ? 2.5e-7 : 1e-13;
}

/// Three images that share 300 orientations, with four shifts.
matching_shape make_search(const shape_type &priors)
{
	return { priors, { 3, 1, 1 }, { 300, 1 }, { 4 }, 16, 16 };
}

/// Five images with 200 orientations of their own, with four shifts.
matching_shape make_own_search(const shape_type &priors)
{
	return { priors, { 5, 1, 1 }, { 5, 200, 1 }, { 4 }, 16, 16 };
}

/// Forty images that share 130 orientations, with eight shifts.
matching_shape make_tall_search(const shape_type &priors)
{
	return { priors, { 40, 1, 1 }, { 130, 1 }, { 8 }, 8, 9 };
}

/// What a matching cut by a budget did.
struct cut_result
{
	made_program whole;
	made_program cut;
	std::vector<unsigned char> whole_bits;
	std::vector<unsigned char> cut_bits;
};

/**
 * @brief Match with the limits of the configuration and with a part of
 * the scratch that takes.
 */
cut_result match_cut(
	const matching_shape &shape,
	numerical_type type,
	double part,
	const execution_context &context
)
{
	const auto window = em::gridding_window::linear();
	const auto inputs = make_inputs(shape, type, context);
	cut_result result{};
	result.whole =
		make_program(inputs, window, cuda::slice_matching_limits(), context);
	cuda::slice_matching_limits limits;
	limits.scratch_bytes = static_cast<std::size_t>(
		part * static_cast<double>(result.whole.run_bytes)
	);
	result.cut = make_program(inputs, window, limits, context);

	result.whole_bits = launch(
		result.whole.matching, inputs, make_output(inputs[0], context), 0,
		context
	);
	result.cut_bits = launch(
		result.cut.matching, inputs, make_output(inputs[0], context), 0,
		context
	);

	// The program made by hand is the operation's.
	CHECK( result.whole_bits == match(inputs, window, context) );

	// Every score is scored, but those that are minus infinity.
	const auto priors = to_values(read_bits(inputs[0], context), type);
	const auto scores = to_values(result.whole_bits, type);
	REQUIRE( scores.size() == priors.size() );
	std::size_t scored = 0;
	std::size_t kept = 0;
	for (std::size_t i = 0; i < scores.size(); ++i)
	{
		if (std::isfinite(priors[i]))
		{
			scored += std::isfinite(scores[i]) && scores[i] != priors[i];
		}
		else
		{
			kept += scores[i] == priors[i];
		}
	}
	CHECK( scored + kept == scores.size() );
	CHECK( scored > 0 );
	return result;
}

} // anonymous namespace

TEST_CASE(
	"a slice_matching_program should give the same scores when its "
	"columns are cut between the scores",
	"[slice_matching_program]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const matching_context context;
	for (const auto type : real_types)
	{
		// More than a tile of columns still fit with every row.
		const auto result =
			match_cut(make_search({ 3, 300, 4 }), type, 0.6, context.get());

		CHECK( result.whole.run_count == 1 );
		CHECK( result.cut.run_count > 1 );
		CHECK( result.cut.extraction_count == result.cut.run_count );
		CHECK_FALSE( result.cut.accumulates );
		CHECK( result.cut_bits == result.whole_bits );
	}
}

TEST_CASE(
	"a slice_matching_program should keep the sums of a score across the "
	"runs that cut its columns",
	"[slice_matching_program]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const matching_context context;
	for (const auto type : real_types)
	{
		SECTION( "orientations summed" )
		{
			const auto result =
				match_cut(make_search({ 3, 1, 4 }), type, 0.6, context.get());

			CHECK( result.cut.run_count > 1 );
			CHECK( result.cut.extraction_count == result.cut.run_count );
			CHECK( result.cut.accumulates );
			check_close(
				result.cut_bits, result.whole_bits, type,
				get_sum_tolerance(type)
			);
		}

		SECTION( "every axis summed" )
		{
			const auto result =
				match_cut(make_search({}), type, 0.4, context.get());

			CHECK( result.cut.run_count > 1 );
			CHECK( result.cut.accumulates );
			check_close(
				result.cut_bits, result.whole_bits, type,
				get_sum_tolerance(type)
			);
		}

		SECTION( "orientations and shifts summed" )
		{
			const auto result =
				match_cut(make_search({ 3, 1, 1 }), type, 0.4, context.get());

			CHECK( result.cut.run_count > 1 );
			CHECK( result.cut.accumulates );
			check_close(
				result.cut_bits, result.whole_bits, type,
				get_sum_tolerance(type)
			);
		}
	}
}

TEST_CASE(
	"a slice_matching_program should give the same scores when the images "
	"with orientations of their own are cut",
	"[slice_matching_program]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const matching_context context;
	for (const auto type : real_types)
	{
		SECTION( "between the scores" )
		{
			const auto result = match_cut(
				make_own_search({ 5, 200, 4 }), type, 0.5, context.get()
			);

			CHECK( result.cut.run_count > 1 );
			CHECK_FALSE( result.cut.accumulates );
			CHECK( result.cut_bits == result.whole_bits );
		}

		SECTION( "within a score, whose sums are kept" )
		{
			const auto result = match_cut(
				make_own_search({ 1, 200, 4 }), type, 0.5, context.get()
			);

			CHECK( result.cut.run_count > 1 );
			CHECK( result.cut.accumulates );
			check_close(
				result.cut_bits, result.whole_bits, type,
				get_sum_tolerance(type)
			);
		}
	}
}

TEST_CASE(
	"a slice_matching_program should extract a range of slices once and "
	"match it against its rows in several runs",
	"[slice_matching_program]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const matching_context context;
	for (const auto type : real_types)
	{
		SECTION( "a score per image" )
		{
			const auto result = match_cut(
				make_tall_search({ 40, 130, 8 }), type, 0.2, context.get()
			);

			CHECK( result.cut.run_count > result.cut.extraction_count );
			CHECK_FALSE( result.cut.accumulates );
			CHECK( result.cut_bits == result.whole_bits );
		}

		SECTION( "images summed, whose sums are kept" )
		{
			const auto result = match_cut(
				make_tall_search({ 1, 130, 8 }), type, 0.2, context.get()
			);

			CHECK( result.cut.run_count > result.cut.extraction_count );
			CHECK( result.cut.accumulates );
			check_close(
				result.cut_bits, result.whole_bits, type,
				get_sum_tolerance(type)
			);
		}
	}
}

TEST_CASE(
	"a slice_matching_program should give the same bits on every launch, "
	"whatever its scratch holds",
	"[slice_matching_program]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const matching_context context;
	const auto &on_device = context.get();
	const auto window = em::gridding_window::linear();
	for (const auto type : real_types)
	{
		// Cut within a score, so that the sums kept across runs are part
		// of the scratch too.
		const auto inputs = make_inputs(make_search({ 3, 1, 4 }), type, on_device);
		const auto whole = make_program(
			inputs, window, cuda::slice_matching_limits(), on_device
		);
		cuda::slice_matching_limits limits;
		limits.scratch_bytes = whole.run_bytes / 3;
		const auto cut = make_program(inputs, window, limits, on_device);
		REQUIRE( cut.accumulates );

		for (const auto *made : { &whole, &cut })
		{
			const auto first = launch(
				made->matching, inputs, make_output(inputs[0], on_device), 0,
				on_device
			);

			CHECK(
				launch(
					made->matching, inputs, make_output(inputs[0], on_device),
					0, on_device
				) == first
			);
			CHECK(
				launch(
					made->matching, inputs, make_output(inputs[0], on_device),
					0xA5, on_device
				) == first
			);
			CHECK(
				launch(
					made->matching, inputs, make_output(inputs[0], on_device),
					0xFF, on_device
				) == first
			);
		}
	}
}

TEST_CASE(
	"a slice_matching_program should give in place the scores it gives "
	"apart, in one run and in several",
	"[slice_matching_program]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const matching_context context;
	const auto &on_device = context.get();
	const auto window = em::gridding_window::linear();
	const std::vector<matching_shape> shapes = {
		make_search({ 3, 300, 4 }),
		make_search({ 3, 1, 4 }),
		make_own_search({ 5, 200, 4 }),
		make_tall_search({ 40, 130, 8 }),
		make_tall_search({ 1, 130, 8 }),
	};
	for (const auto type : real_types)
	{
		for (std::size_t i = 0; i < shapes.size(); ++i)
		{
			auto inputs = make_inputs(shapes[i], type, on_device);
			const auto whole = make_program(
				inputs, window, cuda::slice_matching_limits(), on_device
			);
			cuda::slice_matching_limits limits;
			limits.scratch_bytes = whole.run_bytes / 4;
			for (const auto &used : { cuda::slice_matching_limits(), limits })
			{
				const auto made =
					make_program(inputs, window, used, on_device);
				const auto apart = launch(
					made.matching, inputs, make_output(inputs[0], on_device),
					0, on_device
				);
				// The scores to add to are written: a copy stands for them.
				auto written = make_inputs(shapes[i], type, on_device);

				INFO( i << " " << made.run_count );
				CHECK(
					launch(
						made.matching, written, written[0], 0, on_device
					) == apart
				);
			}
		}
	}
}

TEST_CASE(
	"a slice_matching_program should sum the samples of a slice in parts "
	"of the length given",
	"[slice_matching_program]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	// A slice of 16 has more samples than a part of 16 or of 48: the
	// scores are those of one part but for the rounding of the sums of a
	// part, which are in the type of the operands.
	const matching_context context;
	const auto &on_device = context.get();
	const auto window = em::gridding_window::linear();
	for (const auto type : real_types)
	{
		const auto inputs =
			make_inputs(make_search({ 3, 300, 4 }), type, on_device);
		const auto whole = launch(
			make_program(
				inputs, window, cuda::slice_matching_limits(), on_device
			).matching,
			inputs, make_output(inputs[0], on_device), 0, on_device
		);

		for (const std::size_t part_samples : { 16, 48 })
		{
			cuda::slice_matching_limits limits;
			limits.part_samples = part_samples;
			const auto made = make_program(inputs, window, limits, on_device);

			const auto bits = launch(
				made.matching, inputs, make_output(inputs[0], on_device), 0,
				on_device
			);

			INFO( part_samples );
			check_close(
				bits, whole, type,
				type == numerical_type::float32 ? 1e-4 : 1e-12
			);
			CHECK( bits != whole );
		}
	}
}

TEST_CASE(
	"match_ctf_slices_likelihood should read the volumes extract_slices keeps",
	"[slice_matching_program]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const matching_context context;
	const auto &on_device = context.get();
	const auto window = em::gridding_window::linear();
	const auto shape = make_search({ 3, 300, 4 });
	const auto inputs =
		make_inputs(shape, numerical_type::float32, on_device);
	const auto get_fills = &cuda::prepared_volumes::get_total_fill_count;

	const auto first = get_fills();
	const auto slices = em::extract_slices(
		inputs[2], inputs[3], inputs[6], shape.slice_extent, window, on_device
	);
	wait(slices);
	CHECK( get_fills() - first == 1 );

	const auto scores = match(inputs, window, on_device);
	CHECK( get_fills() - first == 1 );
	CHECK( match(inputs, window, on_device) == scores );
	CHECK( get_fills() - first == 1 );

	// A volume a command wrote is prepared again.
	auto written = copy(inputs[2], on_device);
	const std::vector<const array*> others = {
		&inputs[0], &inputs[1], &written, &inputs[3], &inputs[4], &inputs[5],
		&inputs[6]
	};
	const auto again = read_bits(
		em::match_ctf_slices_likelihood(
			*others[0], *others[1], *others[2], *others[3], *others[4],
			*others[5], *others[6], window, make_optics(), pixel_size,
			on_device
		),
		on_device
	);
	CHECK( get_fills() - first == 2 );
	CHECK( again == scores );
}
