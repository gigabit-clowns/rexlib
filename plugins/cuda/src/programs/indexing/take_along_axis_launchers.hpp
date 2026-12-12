// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../loops/element_index_tags.hpp"
#include "../../skeletons/lookup/lookup_launcher.hpp"

namespace rexlib
{
namespace cuda
{

/**
 * @brief The kernels of take_along_axis, one for every element type of the
 * value, as @ref lookup_program_builder takes them.
 *
 * A kernel takes the element of the line of the value that the index
 * names, by portable::along_axis_position, and copies it to the result as a
 * word of its size: the element is never converted, so its bits are kept,
 * and types of one size share a kernel.
 */
struct take_along_axis_launchers
{
	/// The kernels are handed no index.
	using indexing_type = no_index_tag;

	/// One result; the value and the indices.
	using table_type = lookup_launch_table<1, 2>;

	/**
	 * @brief Get the launchers.
	 *
	 * @return const table_type& One launcher for every element type, in
	 * the order of numerical_type.
	 */
	static const table_type& get() noexcept;
};

} // namespace cuda
} // namespace rexlib
