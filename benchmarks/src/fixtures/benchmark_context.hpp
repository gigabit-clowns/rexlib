// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/execution_context.hpp>

namespace rexlib
{

/**
 * @brief Make a context on the device the benchmarks run on.
 *
 * The device is that of the current conformance_environment, which main
 * opens. Each context has a dispatcher of its own, so it starts with an
 * empty program cache.
 *
 * @throws std::logic_error When no environment is current.
 */
execution_context make_benchmark_context();

} // namespace rexlib
