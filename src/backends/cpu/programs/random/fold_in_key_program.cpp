// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/random/fold_in_key_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/random/random_key.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <cstdint>

namespace rexlib
{
namespace cpu
{

namespace
{

struct fold_in_key_kernel
{
	void operator()(
		std::uint64_t *result,
		const std::uint64_t *key,
		const std::uint64_t *data
	) const noexcept
	{
		store(result, derive_key(load(key), load(data)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	fold_in_key,
	elementwise_program_builder<
		ops::fold_in_key_operation,
		default_kernel_factory<elementwise_element_adaptor<fold_in_key_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
