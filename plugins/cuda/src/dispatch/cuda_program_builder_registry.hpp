// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/program_builder_registry.hpp>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Access the registry of the CUDA backend's program builders.
 *
 * The plugin's program builders add themselves to it during static
 * initialization, through @ref REXLIB_REGISTER_CUDA_PROGRAM_BUILDER, and
 * @ref cuda_plugin registers them at a catalog's program_service.
 *
 * @return program_builder_registry& The registry.
 */
program_builder_registry& get_cuda_program_builder_registry() noexcept;

} // namespace cuda
} // namespace rexlib
