// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../platform/dynamic_shared_object.h"

namespace rexlib
{

class const_array_ref;

/**
 * @brief Wait for the commands that use an array.
 *
 * Blocks the calling thread until the commands that read or write the
 * memory of the array have finished. Commands submitted afterwards are not
 * waited for.
 *
 * It reaches no memory, so it serves storage the host cannot address, and
 * it hands nothing out: the contents of the array stay known to the
 * library. It returns at once when no command uses the array, which is
 * always the case where a backend finishes a command before it returns from
 * its submission.
 *
 * @param array The array to wait for.
 * @throws std::invalid_argument If @p array is not initialized.
 *
 * @see get_host_data
 * @see access_hazard_tracker
 */
REXLIB_API
void wait(const_array_ref array);

} // namespace rexlib
