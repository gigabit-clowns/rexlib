// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/type_rule/type_rule_descriptor.hpp>

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/span.hpp>

namespace rexlib
{

/**
 * @brief Lower the alternatives of a typing rule into a table of descriptors.
 *
 * @tparam AlternativeList type_list of operand_type_rule-s, the
 * `alternative_list_type` of a typing rule. Not empty.
 */
template <typename AlternativeList>
struct type_rule_descriptor_table;

template <typename... Rules>
struct type_rule_descriptor_table<type_list<Rules...>>
{
	/**
	 * @brief Get the table.
	 *
	 * @return span<const type_rule_descriptor> One descriptor per
	 * alternative, in declaration order, in static storage.
	 */
	static span<const type_rule_descriptor> get() noexcept;
};

} // namespace rexlib

#include "type_rule_descriptor_table.inl"
