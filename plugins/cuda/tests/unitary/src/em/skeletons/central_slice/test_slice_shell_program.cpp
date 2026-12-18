// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "slice_matching_test_support.hpp"

#include <em/skeletons/central_slice/slice_matching_program_builder.hpp>
#include <em/skeletons/central_slice/slice_shell_statistic.hpp>

#include "../../../hardware/test_driver.hpp"

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/functional/alignment.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <limits>
#include <random>
#include <vector>

using namespace rexlib;

namespace
{

using namespace cuda::matching_test;

/// Gives the value of an element of an input from its row-major index and
/// the value drawn for it.
using value_map = std::function<double(std::size_t index, double value)>;

/// A correlation: the batches of its operands and its extents.
struct shell_shape
{
	/// The batch of the accumulators, which is that of the outputs.
	shape_type accumulators;
	shape_type images;
	shape_type transforms;
	shape_type shifts;
	shape_type weights;
	/// The extent n of the images.
	std::size_t slice_extent;
	/// The extent N of the volume.
	std::size_t volume_extent;
};

/// What some inputs of a correlation hold instead of their draws.
struct shell_values
{
	value_map accumulator_map;
	value_map image_map;
	value_map weight_map;
	value_map radial_map;
};

/// The rank of the core of each input of correlate_ctf_slices.
const std::array<std::size_t, 9> core_ranks = {{
	1, 1, 2, 3, 2, 1, 1, 0, 1
}};

/**
 * @brief Make the inputs of a correlation in device memory, in the order
 * of the operation.
 *
 * By default the weights of a third of the blocks along their last axis
 * are 0, and one in five of the rest, so that an image keeps orientations
 * another does not.
 */
std::vector<array> make_inputs(
	const shell_shape &shape,
	numerical_type type,
	const execution_context &context,
	const shell_values &values = shell_values()
)
{
	const auto complex_type = get_complex_type(type);
	const auto n = shape.slice_extent;
	const auto h = n / 2 + 1;
	const auto N = shape.volume_extent;
	const value_map as_drawn = [] (std::size_t, double value)
	{
		return value;
	};
	const auto or_drawn = [&as_drawn] (const value_map &map)
	{
		return map ? map : as_drawn;
	};
	const auto block = shape.weights.empty() ? 1 : shape.weights.back();
	const value_map some_zero = [block] (std::size_t index, double value)
	{
		const auto mixed =
			static_cast<std::uint32_t>(index / block) * 2654435761U;
		return (mixed >> 16) % 3 == 1 || index % 5 == 3 ? 0.0 : value;
	};
	std::mt19937 generator(7);
	std::vector<array> inputs;
	for (int accumulator = 0; accumulator < 2; ++accumulator)
	{
		inputs.push_back(
			make_operand(
				concatenate(shape.accumulators, { h }), type, generator,
				context, or_drawn(values.accumulator_map)
			)
		);
	}
	inputs.push_back(
		make_operand(
			concatenate(shape.images, { n, h }), complex_type, generator,
			context, or_drawn(values.image_map)
		)
	);
	inputs.push_back(
		make_operand(
			{ N, N, N / 2 + 1 }, complex_type, generator, context, as_drawn
		)
	);
	inputs.push_back(
		make_operand(
			concatenate(shape.transforms, { 3, 4 }), type, generator,
			context,
			[] (std::size_t, double value) { return 1.2 * value; }
		)
	);
	inputs.push_back(
		make_operand(
			concatenate(shape.shifts, { 2 }), type, generator, context,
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
			shape.weights, type, generator, context,
			values.weight_map ? values.weight_map : some_zero
		)
	);
	inputs.push_back(
		make_operand(
			{ h }, type, generator, context,
			values.radial_map
				? values.radial_map
				: [] (std::size_t, double value) { return 1.25 + value; }
		)
	);
	return inputs;
}

/// The program of correlate_ctf_slices for some operands, cut by the
/// limits given instead of those of the configuration.
made_program make_program(
	const std::vector<array> &inputs,
	const em::gridding_window &window,
	const cuda::slice_matching_limits &limits,
	const execution_context &context
)
{
	return cuda::matching_test::make_program(
		inputs,
		make_span(core_ranks),
		make_statistic<cuda::slice_shell_statistic>(),
		window,
		limits,
		context
	);
}

/// Launch a program with outputs of its own, both of the accumulators'
/// shapes.
std::vector<unsigned char> launch_apart(
	const made_program &made,
	const std::vector<array> &inputs,
	int fill,
	const execution_context &context
)
{
	const auto cross = make_output(inputs[0], context);
	const auto power = make_output(inputs[1], context);
	return launch(made.matching, inputs, { &cross, &power }, fill, context);
}

/// The sums of the operation itself.
std::vector<unsigned char> correlate(
	const std::vector<array> &inputs,
	const em::gridding_window &window,
	const execution_context &context
)
{
	const auto sums = em::correlate_ctf_slices(
		inputs[0], inputs[1], inputs[2], inputs[3], inputs[4], inputs[5],
		inputs[6], inputs[7], inputs[8], window, make_optics(), pixel_size,
		context
	);
	auto result = read_bits(sums.first, context);
	const auto power = read_bits(sums.second, context);
	result.insert(result.end(), power.begin(), power.end());
	return result;
}

/// How far the sums of a type may lie when they are kept across runs,
/// which adds them in double in another order.
double get_sum_tolerance(numerical_type type) noexcept
{
	return type == numerical_type::float32 ? 2.5e-7 : 1e-13;
}

/// Three images that share 300 orientations, with four shifts: a weight
/// per hypothesis.
shell_shape make_search(const shape_type &accumulators)
{
	return {
		accumulators, { 3, 1, 1 }, { 300, 1 }, { 4 }, { 3, 300, 4 }, 16, 16
	};
}

/// Five images with 200 orientations of their own, with four shifts.
shell_shape make_own_search(const shape_type &accumulators)
{
	return {
		accumulators, { 5, 1, 1 }, { 5, 200, 1 }, { 4 }, { 5, 200, 4 }, 16,
		16
	};
}

/// What a correlation cut by a budget did.
struct cut_result
{
	made_program whole;
	made_program cut;
	std::vector<unsigned char> whole_bits;
	std::vector<unsigned char> cut_bits;
};

/**
 * @brief Correlate with the limits of the configuration and with a part
 * of the scratch that takes.
 */
cut_result correlate_cut(
	const shell_shape &shape,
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

	result.whole_bits = launch_apart(result.whole, inputs, 0, context);
	result.cut_bits = launch_apart(result.cut, inputs, 0, context);

	// The program made by hand is the operation's, and it adds something.
	CHECK( result.whole_bits == correlate(inputs, window, context) );
	auto accumulators = read_bits(inputs[0], context);
	const auto power = read_bits(inputs[1], context);
	accumulators.insert(accumulators.end(), power.begin(), power.end());
	CHECK( result.whole_bits != accumulators );
	return result;
}

/// Whether every run holds whole kept columns, or a part of the columns
/// of one kept element and no other.
bool holds_kept_columns(
	const made_program &made,
	std::int64_t reduced_columns
)
{
	for (const auto &run : made.runs)
	{
		const auto first = run.ranges.first_column;
		const auto count = run.ranges.column_count;
		const auto whole =
			first % reduced_columns == 0 && count % reduced_columns == 0;
		const auto within =
			first / reduced_columns == (first + count - 1) / reduced_columns;
		if (!whole && !within)
		{
			return false;
		}
	}
	return true;
}

} // anonymous namespace

TEST_CASE(
	"a slice_shell program should give the same sums when its columns are "
	"cut between the elements",
	"[slice_shell_program]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const matching_context context;
	for (const auto type : real_types)
	{
		const auto result = correlate_cut(
			make_search({ 3, 300, 4 }), type, 0.5, context.get()
		);

		CHECK( result.whole.run_count == 1 );
		CHECK( result.cut.run_count > 1 );
		CHECK_FALSE( result.cut.accumulates );
		CHECK( result.cut_bits == result.whole_bits );
	}
}

TEST_CASE(
	"a slice_shell program should take the columns of a kept element "
	"whole, and cut the images instead",
	"[slice_shell_program]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const matching_context context;
	for (const auto type : real_types)
	{
		SECTION( "an element per image, which no run cuts" )
		{
			const auto result = correlate_cut(
				make_search({ 3, 1, 4 }), type, 0.5, context.get()
			);

			CHECK( result.cut.run_count > 1 );
			CHECK( holds_kept_columns(result.cut, 300) );
			CHECK( result.cut.extraction_count == 1 );
			CHECK_FALSE( result.cut.accumulates );
			CHECK( result.cut_bits == result.whole_bits );
		}

		SECTION( "images summed, whose sums are kept" )
		{
			const auto result =
				correlate_cut(make_search({ 4 }), type, 0.5, context.get());

			CHECK( result.cut.run_count > 1 );
			CHECK( holds_kept_columns(result.cut, 300) );
			CHECK( result.cut.accumulates );
			check_close(
				result.cut_bits, result.whole_bits, type,
				get_sum_tolerance(type)
			);
		}
	}
}

TEST_CASE(
	"a slice_shell program should keep the sums of the images with "
	"orientations of their own across the runs that cut them",
	"[slice_shell_program]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const matching_context context;
	for (const auto type : real_types)
	{
		SECTION( "an element per image" )
		{
			const auto result = correlate_cut(
				make_own_search({ 5, 1, 4 }), type, 0.3, context.get()
			);

			CHECK( result.cut.run_count > 1 );
			CHECK( holds_kept_columns(result.cut, 200) );
			CHECK_FALSE( result.cut.accumulates );
			CHECK( result.cut_bits == result.whole_bits );
		}

		SECTION( "images summed" )
		{
			const auto result = correlate_cut(
				make_own_search({ 1, 200, 4 }), type, 0.3, context.get()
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
	"a slice_shell program should give the same bits on every launch, "
	"whatever its scratch holds",
	"[slice_shell_program]"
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
		// Images summed and cut, so that the sums by unit and the sums kept
		// across runs are part of the scratch.
		const auto inputs = make_inputs(make_search({ 4 }), type, on_device);
		const auto whole = make_program(
			inputs, window, cuda::slice_matching_limits(), on_device
		);
		REQUIRE( whole.scratch.unit_shells > 0 );
		cuda::slice_matching_limits limits;
		limits.scratch_bytes = whole.run_bytes / 2;
		const auto cut = make_program(inputs, window, limits, on_device);
		REQUIRE( cut.accumulates );

		for (const auto *made : { &whole, &cut })
		{
			const auto first = launch_apart(*made, inputs, 0, on_device);

			CHECK( launch_apart(*made, inputs, 0, on_device) == first );
			CHECK( launch_apart(*made, inputs, 0xA5, on_device) == first );
			CHECK( launch_apart(*made, inputs, 0xFF, on_device) == first );
		}
	}
}

TEST_CASE(
	"a slice_shell program should give in place the sums it gives apart, "
	"in one run and in several",
	"[slice_shell_program]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const matching_context context;
	const auto &on_device = context.get();
	const auto window = em::gridding_window::linear();
	const std::vector<shell_shape> shapes = {
		make_search({ 3, 300, 4 }),
		make_search({ 3, 1, 4 }),
		make_search({ 4 }),
		make_own_search({ 1, 200, 4 }),
	};
	for (const auto type : real_types)
	{
		for (std::size_t i = 0; i < shapes.size(); ++i)
		{
			const auto inputs = make_inputs(shapes[i], type, on_device);
			const auto whole = make_program(
				inputs, window, cuda::slice_matching_limits(), on_device
			);
			cuda::slice_matching_limits limits;
			limits.scratch_bytes = whole.run_bytes / 3;
			for (const auto &used : { cuda::slice_matching_limits(), limits })
			{
				const auto made =
					make_program(inputs, window, used, on_device);
				const auto apart = launch_apart(made, inputs, 0, on_device);
				// The accumulators are written: a copy stands for them.
				const auto written = make_inputs(shapes[i], type, on_device);

				INFO( i << " " << made.run_count );
				CHECK(
					launch(
						made.matching, written, { &written[0], &written[1] },
						0, on_device
					) == apart
				);
			}
		}
	}
}

TEST_CASE(
	"a slice_shell program should give the accumulators at the shells "
	"past the last with a radial weight",
	"[slice_shell_program]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	// Images of 16, so 9 shells, of which the first 4 are read.
	const matching_context context;
	const auto &on_device = context.get();
	const auto window = em::gridding_window::linear();
	const std::size_t shells = 9;
	shell_values values;
	values.radial_map = [] (std::size_t index, double value)
	{
		return index < 4 ? 1.25 + value : 0.0;
	};
	for (const auto type : real_types)
	{
		const auto inputs =
			make_inputs(make_search({ 3, 1, 4 }), type, on_device, values);
		const auto made = make_program(
			inputs, window, cuda::slice_matching_limits(), on_device
		);
		const auto sums =
			to_values(launch_apart(made, inputs, 0, on_device), type);
		auto accumulators = to_values(read_bits(inputs[0], on_device), type);
		const auto power = to_values(read_bits(inputs[1], on_device), type);
		accumulators.insert(accumulators.end(), power.begin(), power.end());
		REQUIRE( sums.size() == accumulators.size() );

		std::size_t past = 0;
		std::size_t read = 0;
		for (std::size_t i = 0; i < sums.size(); ++i)
		{
			if (i % shells >= 4)
			{
				past += sums[i] == accumulators[i] ? 1 : 0;
			}
			else
			{
				read += sums[i] != accumulators[i] ? 1 : 0;
			}
		}
		CHECK( past == sums.size() / shells * 5 );
		CHECK( read > 0 );
	}
}

TEST_CASE(
	"a slice_shell program should not read what a weight of 0 skips, and "
	"add +0 where nothing is live",
	"[slice_shell_program]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	// The first image is not a number, and every weight of it is 0. The
	// accumulators of its elements are -0, so that they become +0.
	const matching_context context;
	const auto &on_device = context.get();
	const auto window = em::gridding_window::linear();
	const auto shape = make_search({ 3, 1, 4 });
	const std::size_t shells = 9;
	const auto image_values = 2 * 16 * shells;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	shell_values values;
	values.image_map = [image_values, nan] (std::size_t index, double value)
	{
		return index < image_values ? nan : value;
	};
	values.weight_map = [] (std::size_t index, double value)
	{
		return index < 300 * 4 || index % 7 == 2 ? 0.0 : value;
	};
	values.accumulator_map = [shells] (std::size_t index, double value)
	{
		return index < 4 * shells ? -0.0 : value;
	};
	for (const auto type : real_types)
	{
		const auto inputs = make_inputs(shape, type, on_device, values);
		for (const auto part : { 1.0, 0.3 })
		{
			const auto whole = make_program(
				inputs, window, cuda::slice_matching_limits(), on_device
			);
			cuda::slice_matching_limits limits;
			limits.scratch_bytes = static_cast<std::size_t>(
				part * static_cast<double>(whole.run_bytes)
			);
			const auto made = make_program(inputs, window, limits, on_device);
			const auto bits = launch_apart(made, inputs, 0, on_device);
			const auto sums = to_values(bits, type);
			const std::size_t size = is_single(type) ? 4 : 8;
			const auto per_output = sums.size() / 2;

			std::size_t positive_zeros = 0;
			std::size_t finite = 0;
			for (std::size_t i = 0; i < sums.size(); ++i)
			{
				finite += std::isfinite(sums[i]) ? 1 : 0;
				if (i % per_output < 4 * shells)
				{
					// No bit is set: +0.
					std::size_t set = 0;
					for (std::size_t b = 0; b < size; ++b)
					{
						set += bits[i * size + b] != 0 ? 1 : 0;
					}
					positive_zeros += set == 0 ? 1 : 0;
				}
			}
			INFO( part );
			CHECK( finite == sums.size() );
			CHECK( positive_zeros == 2 * 4 * shells );
		}
	}
}
