// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "mock_operation.hpp"
#include "mock_operation_signature.hpp"

#include <rexlib/core/operation/operation_descriptor.hpp>

#include <trompeloeil.hpp>

#include <memory>
#include <vector>

namespace rexlib
{

/**
 * @brief A mock operation whose signature accepts any operands.
 */
class accepting_mock_operation
	: public mock_operation
{
public:
	accepting_mock_operation()
		: m_descriptor("rexlib.test", "accepting", {}, {})
	{
		m_expectations.push_back(
			NAMED_ALLOW_CALL(*this, get_descriptor())
				.LR_RETURN(m_descriptor)
		);
		m_expectations.push_back(
			NAMED_ALLOW_CALL(*this, get_signature())
				.LR_RETURN(m_signature)
		);
		m_expectations.push_back(
			NAMED_ALLOW_CALL(
				m_signature,
				accept(
					ANY(const operation_descriptor&),
					ANY(span<const operand_specification>),
					ANY(span<const operand_specification>)
				)
			)
		);
	}

private:
	operation_descriptor m_descriptor;
	mock_operation_signature m_signature;
	std::vector<std::unique_ptr<trompeloeil::expectation>> m_expectations;
};

} // namespace rexlib
