// SPDX-License-Identifier: GPL-3.0-only

#include "type_rule_descriptor_table.hpp"

#include <rexlib/core/operation/type_rule/type_rule_descriptor_of.hpp>

#include <array>

namespace rexlib
{

template <typename... Rules>
inline
span<const type_rule_descriptor>
type_rule_descriptor_table<type_list<Rules...>>::get() noexcept
{
	static const std::array<type_rule_descriptor, sizeof...(Rules)> table =
	{{
		type_rule_descriptor_of<Rules>::get()...
	}};

	return make_span(table.data(), table.size());
}

} // namespace rexlib
