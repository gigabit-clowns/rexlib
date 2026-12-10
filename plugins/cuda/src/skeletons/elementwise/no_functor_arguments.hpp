// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace rexlib
{
namespace cuda
{

/**
 * @brief Reads no argument of the operation: what the builder of an
 * elementwise program is given when the kernel takes none.
 */
struct no_functor_arguments
{
};

} // namespace cuda
} // namespace rexlib
