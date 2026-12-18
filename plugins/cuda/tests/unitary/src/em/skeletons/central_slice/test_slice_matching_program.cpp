// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <cuda_plugin.hpp>
#include <em/programs/alignment/ctf_transfer.hpp>
#include <em/programs/alignment/match_ctf_slices_launchers.hpp>
#include <em/skeletons/central_slice/prepared_volumes.hpp>
#include <em/skeletons/central_slice/slice_matching_layout.hpp>
#include <em/skeletons/central_slice/slice_matching_program_builder.hpp>
#include <em/skeletons/central_slice/slice_score_statistic.hpp>
#include <hardware/caching_allocator/cuda_buffer.hpp>
#include <hardware/error.hpp>

#include "../../../hardware/test_driver.hpp"

#include <rexlib/core/dispatch/dispatcher.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/program_service.hpp>
#include <rexlib/core/dispatch/slice_matching_layout_plan.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/command.hpp>
#include <rexlib/core/hardware/command_queue.hpp>
#include <rexlib/core/hardware/command_token.hpp>
#include <rexlib/core/hardware/device_context.hpp>
#include <rexlib/core/hardware/device_index.hpp>
#include <rexlib/core/hardware/device_service.hpp>
#include <rexlib/core/hardware/memory_allocator.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/hardware/program.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/array_wait.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/service_catalog.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/functional/alignment.hpp>
#include <rexlib/em/functional/projection.hpp>
#include <rexlib/em/ops/alignment/match_ctf_slices_operation.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/parameters/weight_precision.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/transfer.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <random>
#include <utility>
#include <vector>

#include <cuda_runtime.h>

using namespace rexlib;

namespace
{

using shape_type = std::vector<std::size_t>;

/// The size of a pixel of the cases, in angstroms.
const double pixel_size = 2.0;

em::ctf_optics make_optics()
{
	return em::ctf_optics(300.0, 2.7, 0.1);
}

/// A device context of the plugin, through an eager dispatcher.
class matching_context
{
public:
	matching_context()
		: m_catalog()
		, m_context(make_context(m_catalog))
	{
	}

	const execution_context& get() const noexcept
	{
		return m_context;
	}

private:
	service_catalog m_catalog;
	execution_context m_context;

	static execution_context make_context(service_catalog &catalog)
	{
		cuda::cuda_plugin().register_at(catalog);
		return execution_context(
			device_context(
				catalog.get_service<device_service>()->create_device_session(
					device_index("cuda", 0)
				)
			),
			make_eager_dispatcher(catalog.get_service<program_service>())
		);
	}
};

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

shape_type concatenate(const shape_type &batch, const shape_type &core)
{
	auto result = batch;
	result.insert(result.end(), core.begin(), core.end());
	return result;
}

bool is_single(numerical_type type) noexcept
{
	return type == numerical_type::float32 ||
		type == numerical_type::complex_float32;
}

/**
 * @brief Make an array in device memory with values a function gives, each
 * from its index among the real values of the array and a draw in [-1, 1).
 */
template <typename Map>
array make_operand(
	const shape_type &extents,
	numerical_type type,
	std::mt19937 &generator,
	const execution_context &context,
	Map map
)
{
	auto host = empty(
		make_contiguous_array_descriptor(make_span(extents), type),
		memory_resource_affinity::host,
		context
	);
	const auto is_complex =
		type == numerical_type::complex_float32 ||
		type == numerical_type::complex_float64;
	std::size_t count = is_complex ? 2 : 1;
	for (const auto extent : extents)
	{
		count *= extent;
	}
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	auto *data = get_host_data(array_ref(host));
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto value = map(i, unit(generator));
		if (is_single(type))
		{
			static_cast<float*>(data)[i] = static_cast<float>(value);
		}
		else
		{
			static_cast<double*>(data)[i] = value;
		}
	}

	auto result =
		transfer_copy(host, memory_resource_affinity::device, context);
	wait(result);
	return result;
}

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

/// A program made by hand and what its build says of it.
struct made_program
{
	std::shared_ptr<program> matching;
	std::size_t run_count;
	/// The runs that extract their slices.
	std::size_t extraction_count;
	bool accumulates;
	/// The scratch of the largest run.
	std::size_t run_bytes;
};

/**
 * @brief Make the program of match_ctf_slices for some operands, cut by
 * the limits given instead of those of the configuration.
 */
made_program make_program(
	const std::vector<array> &inputs,
	const em::gridding_window &window,
	const cuda::slice_matching_limits &limits,
	const execution_context &context
)
{
	std::vector<operand_descriptor> input_descriptors;
	for (const auto &input : inputs)
	{
		input_descriptors.emplace_back(input.get_descriptor());
	}
	const std::array<operand_descriptor, 1> output_descriptors = {{
		input_descriptors[0]
	}};
	const std::array<std::size_t, 7> core_ranks = {{ 0, 2, 3, 2, 1, 1, 1 }};
	const auto matching_inputs = cuda::slice_score_statistic::inputs;
	const std::array<std::size_t, 2> shift_inputs = {{
		matching_inputs.shift,
		matching_inputs.mark
	}};
	const slice_matching_layout_plan plan(
		make_span(output_descriptors),
		make_span(input_descriptors),
		make_span(core_ranks),
		matching_inputs.image,
		matching_inputs.volume,
		matching_inputs.transform,
		make_span(shift_inputs)
	);
	const cuda::slice_matching_statistic statistic{
		matching_inputs,
		cuda::slice_score_statistic::skipping_mark,
		&cuda::slice_score_statistic::find
	};
	auto build = cuda::make_slice_matching_build(
		plan,
		statistic,
		make_span(output_descriptors),
		make_span(input_descriptors),
		limits
	);
	REQUIRE( cuda::can_match_slices(window, build) );

	made_program result{};
	result.run_count = build.runs.size();
	result.extraction_count = static_cast<std::size_t>(
		std::count_if(
			build.runs.begin(),
			build.runs.end(),
			[] (const cuda::slice_matching_program_run &run)
			{
				return run.extracts;
			}
		)
	);
	result.accumulates = build.operands.accumulates != 0;
	result.run_bytes = build.scratch.get_run_bytes();

	const em::match_ctf_slices_operation operation(
		window, make_optics(), pixel_size
	);
	const auto parameters = cuda::ctf_transfer::make_parameters(
		operation,
		static_cast<std::size_t>(build.operands.slice_extent)
	);
	std::vector<unsigned char> bytes(sizeof(parameters));
	std::memcpy(bytes.data(), &parameters, sizeof(parameters));
	const auto real_type = build.real_type;
	result.matching = cuda::make_slice_matching_program(
		window,
		em::weight_precision::exact,
		build,
		cuda::match_ctf_slices_rows_launchers::find(real_type),
		std::move(bytes),
		*context.get_device_context().get_active_queue(),
		nullptr
	);
	return result;
}

/// The bits of the elements of an array, from the device.
std::vector<unsigned char> read_bits(
	const array &values,
	const execution_context &context
)
{
	const auto host = to_host_copy(values, context);
	shape_type extents;
	host.get_descriptor().get_layout().get_extents(extents);
	std::size_t size =
		is_single(host.get_descriptor().get_data_type()) ? 4 : 8;
	for (const auto extent : extents)
	{
		size *= extent;
	}
	const auto *data = static_cast<const unsigned char*>(
		get_host_data(const_array_ref(host))
	);
	return std::vector<unsigned char>(data, data + size);
}

/**
 * @brief Launch a program by hand and wait for it.
 *
 * @param matching The program.
 * @param inputs The inputs, which nothing writes.
 * @param output The scores, which nothing uses. May be the first input.
 * @param fill What to write over the scratch before the launch.
 * @param context The context of the device.
 * @return std::vector<unsigned char> The bits of the scores.
 */
std::vector<unsigned char> launch(
	const std::shared_ptr<program> &matching,
	const std::vector<array> &inputs,
	const array &output,
	int fill,
	const execution_context &context
)
{
	const auto &device = context.get_device_context();
	const auto &queue = device.get_active_queue();

	std::vector<std::shared_ptr<const buffer>> input_buffers;
	for (const auto &input : inputs)
	{
		input_buffers.push_back(const_array_ref(input).share_storage());
	}
	// The storage of an array of the test, which is not const.
	std::vector<std::shared_ptr<buffer>> output_buffers = {
		std::const_pointer_cast<buffer>(
			const_array_ref(output).share_storage()
		)
	};
	std::vector<std::shared_ptr<buffer>> scratch;
	for (const auto &requirement : matching->get_scratch_requirements())
	{
		command_token pending;
		scratch.push_back(
			device.get_allocator(requirement.get_affinity())->allocate(
				requirement.get_size(),
				requirement.get_alignment(),
				queue.get(),
				pending
			)
		);
		if (!pending.is_empty())
		{
			pending.wait();
		}
		REXLIB_CUDA_CHECK(
			cudaMemset(
				cuda::cuda_buffer::cast(*scratch.back()).get_device_ptr(),
				fill,
				requirement.get_size()
			)
		);
	}

	command launched(matching);
	launched.bind_outputs(std::move(output_buffers))
		.bind_inputs(std::move(input_buffers))
		.bind_scratch(std::move(scratch));
	queue->submit(std::move(launched)).wait();
	return read_bits(output, context);
}

/// An array of the device with the shape and the type of another.
array make_output(const array &like, const execution_context &context)
{
	auto result = empty(
		like.get_descriptor(),
		memory_resource_affinity::device,
		context
	);
	wait(result);
	return result;
}

/// A copy of an array of the device.
array copy(const array &values, const execution_context &context)
{
	auto result =
		transfer_copy(values, memory_resource_affinity::device, context);
	wait(result);
	return result;
}

/// The scores of some bits.
std::vector<double> to_scores(
	const std::vector<unsigned char> &bits,
	numerical_type type
)
{
	const std::size_t size = is_single(type) ? 4 : 8;
	std::vector<double> result(bits.size() / size);
	for (std::size_t i = 0; i < result.size(); ++i)
	{
		if (is_single(type))
		{
			float value;
			std::memcpy(&value, bits.data() + i * size, size);
			result[i] = static_cast<double>(value);
		}
		else
		{
			std::memcpy(&result[i], bits.data() + i * size, size);
		}
	}
	return result;
}

/**
 * @brief Check that two launches gave the same scores but for rounding:
 * minus infinity where the other has it, and otherwise within a part of
 * the largest score.
 */
void check_close(
	const std::vector<unsigned char> &bits,
	const std::vector<unsigned char> &expected_bits,
	numerical_type type,
	double relative
)
{
	const auto scores = to_scores(bits, type);
	const auto expected = to_scores(expected_bits, type);
	REQUIRE( scores.size() == expected.size() );
	double scale = 1.0;
	for (const auto value : expected)
	{
		if (std::isfinite(value))
		{
			scale = std::max(scale, std::abs(value));
		}
	}
	std::size_t far = 0;
	for (std::size_t i = 0; i < scores.size(); ++i)
	{
		const auto same = std::isfinite(expected[i])
			? std::abs(scores[i] - expected[i]) <= relative * scale
			: scores[i] == expected[i];
		far += same ? 0 : 1;
	}
	CHECK( far == 0 );
}

/// The scores of the operation itself.
std::vector<unsigned char> match(
	const std::vector<array> &inputs,
	const em::gridding_window &window,
	const execution_context &context
)
{
	return read_bits(
		em::match_ctf_slices(
			inputs[0], inputs[1], inputs[2], inputs[3], inputs[4],
			inputs[5], inputs[6], window, make_optics(), pixel_size, context
		),
		context
	);
}

const std::array<numerical_type, 2> real_types = {{
	numerical_type::float32,
	numerical_type::float64
}};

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
	const auto priors = to_scores(read_bits(inputs[0], context), type);
	const auto scores = to_scores(result.whole_bits, type);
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
	"match_ctf_slices should read the volumes extract_slices keeps",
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
		em::match_ctf_slices(
			*others[0], *others[1], *others[2], *others[3], *others[4],
			*others[5], *others[6], window, make_optics(), pixel_size,
			on_device
		),
		on_device
	);
	CHECK( get_fills() - first == 2 );
	CHECK( again == scores );
}
