// SPDX-License-Identifier: GPL-3.0-only

#include "conformance_dispatcher.hpp"

#include "operation_support.hpp"

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/core/operation/operation_descriptor.hpp>

#include <sstream>
#include <utility>

namespace rexlib
{

conformance_dispatcher::conformance_dispatcher(
	std::shared_ptr<dispatcher> wrapped,
	std::shared_ptr<const program_service> programs,
	unsupported_policy policy
)
	: m_dispatcher(std::move(wrapped))
	, m_programs(std::move(programs))
	, m_policy(policy)
	, m_sweeping(false)
	, m_dispatch_count(0)
{
}

void conformance_dispatcher::dispatch(
	const operation &operation,
	span<array> output_operands,
	span<const const_array_ref> input_operands,
	const device_context &device
)
{
	++m_dispatch_count;
	const auto support = query_operation_support(
		*m_programs,
		operation,
		span<const array>(output_operands.data(), output_operands.size()),
		input_operands,
		device
	);
	if (support == operation_support::unsupported)
	{
		std::ostringstream message;
		message << operation.get_descriptor()
			<< " is not supported with these operands.";
		if (m_policy == unsupported_policy::skip)
		{
			if (m_sweeping)
			{
				throw skipped_operation(message.str());
			}
			SKIP( message.str() );
		}
		FAIL( message.str() );
	}

	m_dispatcher->dispatch(operation, output_operands, input_operands, device);
}

void conformance_dispatcher::set_sweeping(bool sweeping) noexcept
{
	m_sweeping = sweeping;
}

std::size_t conformance_dispatcher::get_dispatch_count() const noexcept
{
	return m_dispatch_count;
}

} // namespace rexlib
