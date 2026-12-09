// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/dispatcher.hpp>
#include <rexlib/core/dispatch/program_service.hpp>

#include <memory>

namespace rexlib
{

/**
 * @brief How the conformance suite treats an operation its device cannot run.
 */
enum class unsupported_policy
{
	/// The case is skipped.
	skip,
	/// The case fails.
	fail
};

/**
 * @brief A dispatcher that skips or fails the case when the device cannot
 * run an operation.
 *
 * Before each dispatch it asks the program service whether a program can be
 * built for the operands. When none can, it skips or fails the running case,
 * as its policy says; otherwise, and for operands the operation rejects, it
 * hands the operation to the dispatcher it wraps.
 */
class conformance_dispatcher : public dispatcher
{
public:
	conformance_dispatcher(
		std::shared_ptr<dispatcher> wrapped,
		std::shared_ptr<const program_service> programs,
		unsupported_policy policy
	);

	void dispatch(
		const operation &operation,
		span<array> output_operands,
		span<const const_array_ref> input_operands,
		const device_context &device
	) override;

private:
	std::shared_ptr<dispatcher> m_dispatcher;
	std::shared_ptr<const program_service> m_programs;
	unsupported_policy m_policy;
};

} // namespace rexlib
