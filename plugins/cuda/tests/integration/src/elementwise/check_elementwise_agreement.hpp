// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../differential/differential_run.hpp"
#include "elementwise_subject.hpp"

#include <rexlib/core/span.hpp>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Check that two contexts agree on elementwise operations wherever
 * their operands lie.
 *
 * Every type each operation admits, over inputs without axes, without
 * elements and with three axes and, with several inputs, with each one in
 * turn broadcast along an axis and against a single element; each under the
 * whole sweep of layouts, in the device's two memories. Checks too that the
 * operation admits as many types as its subject says.
 *
 * @param runner What runs the cases on both contexts.
 * @param subjects The operations.
 */
void check_agreement_across_layouts(
	const differential_run &runner,
	span<const elementwise_subject> subjects
);

/**
 * @brief Check that two contexts agree on elementwise operations given
 * outputs larger than what their inputs broadcast to.
 *
 * A few types of each operation, with inputs of extents `{5}` and the
 * outputs it deduces for `{3, 5}`.
 *
 * @param runner What runs the cases on both contexts.
 * @param subjects The operations.
 */
void check_agreement_into_larger_outputs(
	const differential_run &runner,
	span<const elementwise_subject> subjects
);

/**
 * @brief Check that two contexts agree on elementwise operations over
 * arrays that fill the grid of a launch and over more axes than a kernel
 * walks.
 *
 * A few types of each operation, over 2^17 elements along one axis, 2^9 by
 * 2^9 along two that do not merge, and 17 axes that alternate.
 *
 * @param runner What runs the cases on both contexts.
 * @param subjects The operations.
 */
void check_agreement_on_large_arrays(
	const differential_run &runner,
	span<const elementwise_subject> subjects
);

/**
 * @brief Check that two contexts agree on elementwise operations that write
 * where they read.
 *
 * Every type each operation admits, under every one-to-one map of its
 * outputs onto inputs of their type. An operation none of whose outputs has
 * the type of an input has no such run and is passed over.
 *
 * @param runner What runs the cases on both contexts.
 * @param subjects The operations.
 */
void check_agreement_in_place(
	const differential_run &runner,
	span<const elementwise_subject> subjects
);

/**
 * @brief Check that two contexts agree on elementwise operations for every
 * combination of the notable values of their inputs.
 *
 * Every type each operation admits, over the notable values its domains
 * hold.
 *
 * @param runner What runs the cases on both contexts.
 * @param subjects The operations.
 */
void check_agreement_on_notable_values(
	const differential_run &runner,
	span<const elementwise_subject> subjects
);

} // namespace cuda
} // namespace rexlib
