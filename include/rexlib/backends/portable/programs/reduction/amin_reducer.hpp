// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "extremum_reducer.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The smallest of the elements folded into one output element.
 *
 * Computes what the `amin` operation computes for each output element.
 * A reducer as @ref sum_reducer describes them, whose members are those of
 * @ref extremum_reducer. `-0` comes before a zero of the opposite sign,
 * as in IEEE 754-2019's `minimum`.
 */
struct amin_reducer : extremum_reducer<extremum::smallest>
{
};

} // namespace portable
} // namespace rexlib
