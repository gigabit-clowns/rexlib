// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "differential_case.hpp"
#include "differential_outcome.hpp"
#include "placement_assignment.hpp"

#include <rexlib/core/dispatch/execution_context.hpp>

#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Run cases on a reference context and on a subject context, and
 * compare what they give.
 *
 * Each run draws the inputs once, in host memory of the reference, and
 * places them for each context in a base of its own, so that nothing one
 * context writes reaches the other. The outputs are compared over their
 * whole bases: what the views reach under the case's tolerance, the rest
 * exactly.
 *
 * A run fails when the reference throws anything but
 * `unsupported_operation_error`, since the case is then wrong; when only
 * one of the contexts has a program for the operation; or when the subject
 * throws.
 */
class differential_run
{
public:
	/**
	 * @brief Construct a runner.
	 *
	 * @param reference The context whose results are expected. Its host
	 * memory holds the drawn values and is the foreign host memory of
	 * both.
	 * @param subject The context to check.
	 */
	differential_run(execution_context reference, execution_context subject);

	differential_run(const differential_run &other) = default;
	differential_run(differential_run &&other) noexcept = default;
	~differential_run() = default;

	differential_run& operator=(const differential_run &other) = default;
	differential_run& operator=(differential_run &&other) noexcept = default;

	/**
	 * @brief Run a case once on each context.
	 *
	 * @param test The case.
	 * @param assignment Where its operands lie, on both contexts.
	 * @param seed The seed of the inputs' values.
	 * @return differential_outcome What became of the run.
	 * @throws std::invalid_argument If @p assignment does not have a
	 * placement for every operand of @p test, leaves an output to the
	 * library that the case gave, or has an output on an input of another
	 * type or of other extents.
	 */
	differential_outcome run(
		const differential_case &test,
		const placement_assignment &assignment,
		std::uint64_t seed
	) const;

private:
	execution_context m_reference;
	execution_context m_subject;
};

} // namespace cuda
} // namespace rexlib
