// SPDX-License-Identifier: GPL-3.0-only

#include "cuda_program_builder_registry.hpp"

namespace rexlib
{
namespace cuda
{

program_builder_registry& get_cuda_program_builder_registry() noexcept
{
	static program_builder_registry registry;
	return registry;
}

} // namespace cuda
} // namespace rexlib
