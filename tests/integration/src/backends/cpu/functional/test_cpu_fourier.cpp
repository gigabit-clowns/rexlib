// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/fourier.hpp>

#include "../../../functional/fixtures/cpu_execution_context_fixture.hpp"

#include <rexlib/functional/creation.hpp>
#include <rexlib/core/exceptions/unsupported_operation_error.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>

using namespace rexlib;

TEST_CASE_METHOD(
	cpu_execution_context_fixture,
	"the transforms turn half precision away",
	"[array_fourier][cpu]"
)
{
	// A transform cannot be widened element by element the way an elementwise
	// kernel can, so this backend has no half precision transform to offer
	// and says so rather than pretending. The operation itself admits the
	// type, which is why this surfaces from dispatch rather than from typing.
	const auto signal = full(
		make_descriptor({ 4 }, numerical_type::float16),
		memory_resource_affinity::device,
		scalar_value(1.0F),
		context
	);
	const const_array_ref signal_ref = signal;

	CHECK_THROWS_AS(
		rexlib::fft(signal_ref, context, nullptr),
		unsupported_operation_error
	);
}
