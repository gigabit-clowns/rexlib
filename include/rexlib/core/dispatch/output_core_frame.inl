// SPDX-License-Identifier: GPL-3.0-only

#include "output_core_frame.hpp"

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/operation/shape_rule/core_placement.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_accessors.hpp>

#include <cstddef>
#include <type_traits>
#include <utility>
#include <vector>

namespace rexlib
{

namespace detail
{

template <typename Op>
inline
core_frame make_output_core_frame(
	const Op &operation,
	std::vector<std::size_t> extents,
	std::integral_constant<core_placement, core_placement::named>
)
{
	using accessors_type =
		shape_rule_accessors<typename Op::shape_rule_type>;

	return core_frame(
		std::move(extents),
		accessors_type::get_named_axes(operation.get_parameters())
	);
}

template <typename Op>
inline
core_frame make_output_core_frame(
	const Op& /*operation*/,
	std::vector<std::size_t> extents,
	std::integral_constant<core_placement, core_placement::trailing>
)
{
	using output_core_type = typename type_list_element<
		0,
		typename Op::shape_rule_type::output_core_list_type
	>::type;
	static_assert(
		!output_core_type::has_run,
		"Trailing core axes are split off by their number, so the core of "
		"the outputs must have a fixed number of axes."
	);

	return make_trailing_core_frame(
		std::move(extents),
		output_core_type::axis_count
	);
}

} // namespace detail

template <typename Op>
inline
core_frame make_output_core_frame(
	const Op &operation,
	span<const operand_descriptor> output_descriptors
)
{
	using placement_type = std::integral_constant<
		core_placement,
		Op::shape_rule_type::placement_type::placement
	>;

	std::vector<std::size_t> extents;
	output_descriptors[0].get_layout().get_extents(extents);
	return detail::make_output_core_frame(
		operation,
		std::move(extents),
		placement_type()
	);
}

} // namespace rexlib
