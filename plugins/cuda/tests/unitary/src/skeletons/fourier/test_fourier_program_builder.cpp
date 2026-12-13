// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/fourier/fourier_program_builder.hpp>

#include <hardware/cuda_command_queue.hpp>
#include <hardware/device_memory_resource.hpp>
#include <hardware/pooled_event_recorder.hpp>
#include <libraries/cufft/fft/cufft_fft.hpp>
#include <skeletons/fourier/complex_fourier_transform.hpp>
#include <skeletons/fourier/complex_to_real_fourier_transform.hpp>
#include <skeletons/fourier/fourier_program.hpp>
#include <skeletons/fourier/real_to_complex_fourier_transform.hpp>

#include "../../hardware/mock/mock_command_queue.hpp"
#include "../../hardware/test_driver.hpp"

#include <rexlib/core/backend_priority.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/core/hardware/program.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operation_id.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/fourier/fft_operation.hpp>
#include <rexlib/ops/fourier/irfft_operation.hpp>
#include <rexlib/ops/fourier/rfft_operation.hpp>
#include <rexlib/ops/parameters/axis_list.hpp>

#include <array>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

using namespace rexlib;

namespace
{

using test_builder = cuda::fourier_program_builder<
	ops::fft_operation,
	cuda::forward_complex_fourier_transform<cuda::cufft_fft>
>;
using test_program = cuda::fourier_program<cuda::cufft_fft>;
using forward_real_builder = cuda::fourier_program_builder<
	ops::rfft_operation,
	cuda::real_to_complex_fourier_transform<cuda::cufft_fft>
>;
using inverse_real_builder = cuda::fourier_program_builder<
	ops::irfft_operation,
	cuda::complex_to_real_fourier_transform<cuda::cufft_fft>
>;

operand_descriptor make_operand(
	const strided_layout &layout,
	numerical_type type,
	const memory_resource &resource
)
{
	return operand_descriptor(layout, type, &resource);
}

/// An fft of some axes of an array on the device.
struct transform_of
{
	transform_of(
		const std::vector<std::size_t> &extents,
		ops::axis_list axes,
		numerical_type input_type = numerical_type::complex_float32,
		numerical_type output_type = numerical_type::complex_float32
	)
		: memory(0)
		, operation(std::move(axes))
		, outputs({{
			make_operand(
				strided_layout::make_contiguous_layout(make_span(extents)),
				output_type,
				memory
			)
		}})
		, inputs({{
			make_operand(
				strided_layout::make_contiguous_layout(make_span(extents)),
				input_type,
				memory
			)
		}})
	{
	}

	cuda::device_memory_resource memory;
	ops::fft_operation operation;
	std::array<operand_descriptor, 1> outputs;
	std::array<operand_descriptor, 1> inputs;
};

/// A transform of some axes between a signal and its half spectrum on the
/// device, the last axis named halved.
template <typename Op>
struct real_transform_of
{
	real_transform_of(
		std::shared_ptr<const Op> op,
		std::vector<std::size_t> signal_extents,
		std::size_t halved,
		numerical_type real_type,
		bool is_forward
	)
		: memory(0)
		, operation(std::move(op))
		, signal(std::move(signal_extents))
		, spectrum(signal)
	{
		spectrum[halved] = signal[halved] / 2 + 1;
		const auto complex_type = make_complex(real_type);
		const auto real_operand = make_operand(
			strided_layout::make_contiguous_layout(make_span(signal)),
			real_type,
			memory
		);
		const auto complex_operand = make_operand(
			strided_layout::make_contiguous_layout(make_span(spectrum)),
			complex_type,
			memory
		);
		outputs = {{ is_forward ? complex_operand : real_operand }};
		inputs = {{ is_forward ? real_operand : complex_operand }};
	}

	cuda::device_memory_resource memory;
	std::shared_ptr<const Op> operation;
	std::vector<std::size_t> signal;
	std::vector<std::size_t> spectrum;
	std::array<operand_descriptor, 1> outputs = {{ operand_descriptor() }};
	std::array<operand_descriptor, 1> inputs = {{ operand_descriptor() }};
};

cuda::cuda_command_queue make_queue()
{
	return cuda::cuda_command_queue(
		0,
		std::make_shared<cuda::pooled_event_recorder>(0),
		cuda::make_test_device_profile()
	);
}

} // anonymous namespace

TEST_CASE(
	"a fourier_program_builder should build the programs of its operation",
	"[fourier_program_builder]"
)
{
	const test_builder builder;

	CHECK(
		builder.get_operation_id() == operation_id::of<ops::fft_operation>()
	);
}

TEST_CASE(
	"a fourier_program_builder should build a copy when no axis is "
	"transformed",
	"[fourier_program_builder]"
)
{
	const test_builder builder;
	cuda::mock_command_queue queue;
	const transform_of transform(
		{ 4, 6 },
		ops::axis_list{},
		numerical_type::float32
	);

	const auto result = builder.build(
		transform.operation,
		make_span(transform.outputs),
		make_span(transform.inputs),
		queue,
		nullptr
	);

	REQUIRE( dynamic_cast<const test_program*>(result.get()) != nullptr );
	CHECK( result->get_scratch_requirements().empty() );
}

TEST_CASE(
	"a fourier_program_builder should not support more axes than a "
	"transform has, nor half precision",
	"[fourier_program_builder]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const test_builder builder;
	auto queue = make_queue();
	const auto suitability = [&](const transform_of &transform)
	{
		return builder.get_suitability(
			transform.operation,
			make_span(transform.outputs),
			make_span(transform.inputs),
			queue
		);
	};

	CHECK(
		suitability(transform_of({ 2, 2, 2, 2 }, ops::axis_list{ 0, 1, 2 })) ==
			backend_priority::normal
	);
	CHECK(
		suitability(
			transform_of({ 2, 2, 2, 2 }, ops::axis_list{ 0, 1, 2, 3 })
		) == backend_priority::unsupported
	);
	CHECK(
		suitability(
			transform_of(
				{ 4 },
				ops::axis_list{ 0 },
				numerical_type::complex_float16,
				numerical_type::complex_float16
			)
		) == backend_priority::unsupported
	);
}

TEST_CASE(
	"a fourier_program_builder should ask for the staging buffer of a staged "
	"output",
	"[fourier_program_builder]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const test_builder builder;
	auto queue = make_queue();
	program_cache cache(4);

	transform_of transform({ 4, 6 }, ops::axis_list{ 0, 1 });
	const std::vector<std::size_t> extents = { 4, 6 };
	const std::vector<std::ptrdiff_t> strides = { 7, 2 };
	transform.outputs[0] = make_operand(
		strided_layout::make_custom_layout(
			make_span(extents),
			make_span(strides),
			0
		),
		numerical_type::complex_float32,
		transform.memory
	);

	const auto result = builder.build(
		transform.operation,
		make_span(transform.outputs),
		make_span(transform.inputs),
		queue,
		&cache
	);

	REQUIRE( dynamic_cast<const test_program*>(result.get()) != nullptr );
	const auto requirements = result->get_scratch_requirements();
	REQUIRE( !requirements.empty() );
	// The staging buffer is last, after a work area if there is one.
	CHECK( requirements.back().get_size() == 24 * 8 );
	CHECK(
		requirements.back().get_affinity() == memory_resource_affinity::device
	);
}

TEST_CASE(
	"a fourier_program_builder of a real transform should not support more "
	"axes than a transform has, nor half precision",
	"[fourier_program_builder]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	auto queue = make_queue();
	const forward_real_builder forward;
	const inverse_real_builder inverse;
	const auto forward_suitability = [&](
		ops::axis_list axes,
		std::vector<std::size_t> extents,
		numerical_type type
	)
	{
		const auto halved = axes.back();
		const real_transform_of<ops::rfft_operation> transform(
			std::make_shared<ops::rfft_operation>(std::move(axes)),
			std::move(extents),
			halved,
			type,
			true
		);
		return forward.get_suitability(
			*transform.operation,
			make_span(transform.outputs),
			make_span(transform.inputs),
			queue
		);
	};
	const auto inverse_suitability = [&](
		ops::axis_list axes,
		std::vector<std::size_t> extents,
		numerical_type type
	)
	{
		const auto halved = axes.back();
		const auto extent = extents[halved];
		const real_transform_of<ops::irfft_operation> transform(
			std::make_shared<ops::irfft_operation>(std::move(axes), extent),
			std::move(extents),
			halved,
			type,
			false
		);
		return inverse.get_suitability(
			*transform.operation,
			make_span(transform.outputs),
			make_span(transform.inputs),
			queue
		);
	};

	const std::vector<std::size_t> extents = { 2, 2, 2, 2 };
	CHECK(
		forward_suitability(
			ops::axis_list{ 0, 1, 2 },
			extents,
			numerical_type::float32
		) == backend_priority::normal
	);
	CHECK(
		forward_suitability(
			ops::axis_list{ 0, 1, 2, 3 },
			extents,
			numerical_type::float32
		) == backend_priority::unsupported
	);
	CHECK(
		forward_suitability(
			ops::axis_list{ 0 },
			{ 4 },
			numerical_type::float16
		) == backend_priority::unsupported
	);
	CHECK(
		inverse_suitability(
			ops::axis_list{ 0, 1, 2 },
			extents,
			numerical_type::float64
		) == backend_priority::normal
	);
	CHECK(
		inverse_suitability(
			ops::axis_list{ 0, 1, 2, 3 },
			extents,
			numerical_type::float64
		) == backend_priority::unsupported
	);
	CHECK(
		inverse_suitability(
			ops::axis_list{ 0 },
			{ 4 },
			numerical_type::float16
		) == backend_priority::unsupported
	);
}

TEST_CASE(
	"a fourier_program_builder of an inverse real transform should ask for "
	"the half spectrum's staging buffer",
	"[fourier_program_builder]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const inverse_real_builder builder;
	auto queue = make_queue();
	program_cache cache(4);
	const real_transform_of<ops::irfft_operation> transform(
		std::make_shared<ops::irfft_operation>(ops::axis_list{ 0, 1 }, 6),
		{ 4, 6 },
		1,
		numerical_type::float32,
		false
	);

	const auto result = builder.build(
		*transform.operation,
		make_span(transform.outputs),
		make_span(transform.inputs),
		queue,
		&cache
	);

	REQUIRE( dynamic_cast<const test_program*>(result.get()) != nullptr );
	const auto requirements = result->get_scratch_requirements();
	REQUIRE( !requirements.empty() );
	CHECK( requirements.back().get_size() == 16 * 8 );
}

TEST_CASE(
	"a fourier_program_builder of a forward real transform should need no "
	"staging buffer for contiguous operands",
	"[fourier_program_builder]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const forward_real_builder builder;
	auto queue = make_queue();
	const real_transform_of<ops::rfft_operation> transform(
		std::make_shared<ops::rfft_operation>(ops::axis_list{ 0, 1 }),
		{ 4, 6 },
		1,
		numerical_type::float64,
		true
	);

	const auto result = builder.build(
		*transform.operation,
		make_span(transform.outputs),
		make_span(transform.inputs),
		queue,
		nullptr
	);

	REQUIRE( dynamic_cast<const test_program*>(result.get()) != nullptr );
	CHECK( result->get_scratch_requirements().empty() );
}
