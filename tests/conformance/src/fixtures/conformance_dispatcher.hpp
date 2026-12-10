// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/dispatcher.hpp>
#include <rexlib/core/dispatch/program_service.hpp>

#include <cstddef>
#include <memory>
#include <stdexcept>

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
 * @brief What a conformance_dispatcher throws, inside a sweep, for an
 * operation its device cannot run.
 */
class skipped_operation : public std::runtime_error
{
public:
	using std::runtime_error::runtime_error;
};

/**
 * @brief A dispatcher that skips or fails the case when the device cannot
 * run an operation.
 *
 * Before each dispatch it asks the program service whether a program can be
 * built for the operands. When none can, it skips or fails the running case,
 * as its policy says; otherwise, and for operands the operation rejects, it
 * hands the operation to the dispatcher it wraps.
 *
 * Inside a sweep, which runs one part of a case after another, an operation
 * the device cannot run under unsupported_policy::skip throws
 * skipped_operation instead, so that only that part is left out.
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

	/**
	 * @brief Begin or end a sweep.
	 *
	 * @param sweeping Whether a sweep is running.
	 */
	void set_sweeping(bool sweeping) noexcept;

	/**
	 * @brief Get how many operations were handed to this dispatcher.
	 */
	std::size_t get_dispatch_count() const noexcept;

private:
	std::shared_ptr<dispatcher> m_dispatcher;
	std::shared_ptr<const program_service> m_programs;
	unsupported_policy m_policy;
	bool m_sweeping;
	std::size_t m_dispatch_count;
};

} // namespace rexlib
