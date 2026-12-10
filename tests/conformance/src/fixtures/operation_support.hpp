// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/span.hpp>

namespace rexlib
{

class array;
class const_array_ref;
class device_context;
class operation;
class program_service;

/**
 * @brief Whether an operation can run on a device with given operands.
 */
enum class operation_support
{
	/// A program of the device can be built for the operands.
	supported,
	/// No program of the device can be built for the operands.
	unsupported,
	/// The operation does not admit the operands, on any device.
	rejected
};

/**
 * @brief Tell whether an operation can run on a device, without running it.
 *
 * Resolves the outputs as the eager dispatcher does: an output with storage
 * is taken as it is, one without is the contiguous array the signature
 * deduces, in the device memory of @p device. Then asks @p programs whether
 * a program can be built for them on the active queue of @p device.
 *
 * @param programs The program service the dispatcher builds with.
 * @param operation The operation.
 * @param outputs The output operands, with or without storage.
 * @param inputs The input operands, each with storage.
 * @param device The device the operation would run on.
 * @return operation_support rejected when the signature does not admit the
 * inputs or the outputs; otherwise whether a program can be built.
 */
operation_support query_operation_support(
	const program_service &programs,
	const operation &operation,
	span<const array> outputs,
	span<const const_array_ref> inputs,
	const device_context &device
);

} // namespace rexlib
