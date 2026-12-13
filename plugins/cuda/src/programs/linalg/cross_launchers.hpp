// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../skeletons/batched_core/batched_core_launcher.hpp"

namespace rexlib
{
namespace cuda
{

/**
 * @brief The kernels of cross, one for every element type, as
 * @ref batched_core_program_builder takes them.
 *
 * A thread takes one pair of vectors: it reads the three components of
 * each in the type its element computes in, takes their product by
 * portable::cross_functor, as the CPU's kernel does, and writes the three
 * components of the result.
 */
struct cross_launchers
{
	/// One result; the two vectors.
	using table_type = batched_core_launch_table<1, 2>;

	/**
	 * @brief Get the launchers.
	 *
	 * @return const table_type& One launcher for every element type, in
	 * the order of numerical_type, null where the type rule does not admit
	 * the type.
	 */
	static const table_type& get() noexcept;
};

} // namespace cuda
} // namespace rexlib
