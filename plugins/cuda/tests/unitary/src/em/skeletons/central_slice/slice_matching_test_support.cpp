// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_test_support.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cuda_plugin.hpp>
#include <em/programs/alignment/ctf_transfer.hpp>
#include <em/programs/alignment/ctf_transfer_rows_launchers.hpp>
#include <hardware/caching_allocator/cuda_buffer.hpp>
#include <hardware/error.hpp>

#include <rexlib/core/dispatch/dispatcher.hpp>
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
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/array_wait.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/em/ops/alignment/match_ctf_slices_likelihood_operation.hpp>
#include <rexlib/em/ops/parameters/weight_precision.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/transfer.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{
namespace matching_test
{

namespace
{

execution_context make_context(service_catalog &catalog)
{
	cuda_plugin().register_at(catalog);
	return execution_context(
		device_context(
			catalog.get_service<device_service>()->create_device_session(
				device_index("cuda", 0)
			)
		),
		make_eager_dispatcher(catalog.get_service<program_service>())
	);
}

} // anonymous namespace

em::ctf_optics make_optics()
{
	return em::ctf_optics(300.0, 2.7, 0.1);
}

const std::array<numerical_type, 2> real_types = {{
	numerical_type::float32,
	numerical_type::float64
}};

matching_context::matching_context()
	: m_catalog()
	, m_context(make_context(m_catalog))
{
}

const execution_context& matching_context::get() const noexcept
{
	return m_context;
}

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

numerical_type get_complex_type(numerical_type real_type) noexcept
{
	return real_type == numerical_type::float32
		? numerical_type::complex_float32
		: numerical_type::complex_float64;
}

array make_device_array(
	const shape_type &extents,
	numerical_type type,
	const std::vector<double> &values,
	const execution_context &context
)
{
	auto host = empty(
		make_contiguous_array_descriptor(make_span(extents), type),
		memory_resource_affinity::host,
		context
	);
	auto *data = get_host_data(array_ref(host));
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		if (is_single(type))
		{
			static_cast<float*>(data)[i] = static_cast<float>(values[i]);
		}
		else
		{
			static_cast<double*>(data)[i] = values[i];
		}
	}

	auto result =
		transfer_copy(host, memory_resource_affinity::device, context);
	wait(result);
	return result;
}

made_program make_program(
	const std::vector<array> &inputs,
	span<const std::size_t> core_ranks,
	const slice_matching_statistic &statistic,
	const em::gridding_window &window,
	const slice_matching_limits &limits,
	const execution_context &context
)
{
	std::vector<operand_descriptor> input_descriptors;
	for (const auto &input : inputs)
	{
		input_descriptors.emplace_back(input.get_descriptor());
	}
	const auto &matching_inputs = statistic.inputs;
	std::vector<operand_descriptor> output_descriptors;
	for (const auto accumulator : matching_inputs.accumulators)
	{
		if (accumulator != slice_matching_inputs::none)
		{
			output_descriptors.push_back(input_descriptors[accumulator]);
		}
	}
	const std::array<std::size_t, 2> shift_inputs = {{
		matching_inputs.shift,
		matching_inputs.mark
	}};
	const slice_matching_layout_plan plan(
		make_span(output_descriptors),
		make_span(input_descriptors),
		core_ranks,
		matching_inputs.image,
		matching_inputs.volume,
		matching_inputs.transform,
		make_span(shift_inputs)
	);
	auto build = make_slice_matching_build(
		plan,
		statistic,
		make_span(output_descriptors),
		make_span(input_descriptors),
		limits
	);
	REQUIRE( can_match_slices(window, build) );

	made_program result{};
	result.run_count = build.runs.size();
	result.extraction_count = static_cast<std::size_t>(
		std::count_if(
			build.runs.begin(),
			build.runs.end(),
			[] (const slice_matching_program_run &run)
			{
				return run.extracts;
			}
		)
	);
	result.accumulates = build.operands.accumulates != 0;
	result.run_bytes = build.scratch.get_run_bytes();
	result.scratch = build.scratch;
	result.runs = build.runs;

	// The CTF of both matchings reads the optics and the size of a pixel.
	const em::match_ctf_slices_likelihood_operation operation(
		window, make_optics(), pixel_size
	);
	const auto parameters = ctf_transfer::make_parameters(
		operation,
		static_cast<std::size_t>(build.operands.slice_extent)
	);
	std::vector<unsigned char> bytes(sizeof(parameters));
	std::memcpy(bytes.data(), &parameters, sizeof(parameters));
	const auto real_type = build.real_type;
	result.matching = make_slice_matching_program(
		window,
		em::weight_precision::exact,
		build,
		ctf_transfer_rows_launchers::find(real_type),
		std::move(bytes),
		*context.get_device_context().get_active_queue(),
		nullptr
	);
	return result;
}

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

std::vector<unsigned char> launch(
	const std::shared_ptr<program> &matching,
	const std::vector<array> &inputs,
	const std::vector<const array*> &outputs,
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
	std::vector<std::shared_ptr<buffer>> output_buffers;
	for (const auto *output : outputs)
	{
		output_buffers.push_back(
			std::const_pointer_cast<buffer>(
				const_array_ref(*output).share_storage()
			)
		);
	}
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
				cuda_buffer::cast(*scratch.back()).get_device_ptr(),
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

	std::vector<unsigned char> result;
	for (const auto *output : outputs)
	{
		const auto bits = read_bits(*output, context);
		result.insert(result.end(), bits.begin(), bits.end());
	}
	return result;
}

std::vector<unsigned char> launch(
	const std::shared_ptr<program> &matching,
	const std::vector<array> &inputs,
	const array &output,
	int fill,
	const execution_context &context
)
{
	return launch(matching, inputs, { &output }, fill, context);
}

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

array copy(const array &values, const execution_context &context)
{
	auto result =
		transfer_copy(values, memory_resource_affinity::device, context);
	wait(result);
	return result;
}

std::vector<double> to_values(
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

void check_close(
	const std::vector<unsigned char> &bits,
	const std::vector<unsigned char> &expected_bits,
	numerical_type type,
	double relative
)
{
	const auto values = to_values(bits, type);
	const auto expected = to_values(expected_bits, type);
	REQUIRE( values.size() == expected.size() );
	double scale = 1.0;
	for (const auto value : expected)
	{
		if (std::isfinite(value))
		{
			scale = std::max(scale, std::abs(value));
		}
	}
	std::size_t far = 0;
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		const auto same = std::isfinite(expected[i])
			? std::abs(values[i] - expected[i]) <= relative * scale
			: values[i] == expected[i];
		far += same ? 0 : 1;
	}
	CHECK( far == 0 );
}

} // namespace matching_test
} // namespace cuda
} // namespace rexlib
