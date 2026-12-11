// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "extremum_location_reducer.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The index of the largest of the elements folded into one output
 * element.
 *
 * Computes what the `argmax` operation computes for each output element.
 * A reducer as @ref sum_reducer describes them, whose members are those of
 * @ref extremum_location_reducer. A NaN is the largest element, zeros of
 * opposite signs tie, and a tie goes to the smaller index.
 */
struct argmax_reducer : extremum_location_reducer<extremum::largest>
{
};

} // namespace portable
} // namespace rexlib
