// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../differential/value_domain.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The inputs of the cases of an elementwise operation: their element
 * types and one of the sets of domains the operation is defined in.
 */
struct elementwise_input_kind
{
	/// The element type the pivot of the type rule takes.
	numerical_type type;
	/// The element type of each input.
	std::vector<numerical_type> input_types;
	/// The domain of each input.
	std::vector<value_domain> domains;
};

} // namespace cuda
} // namespace rexlib
