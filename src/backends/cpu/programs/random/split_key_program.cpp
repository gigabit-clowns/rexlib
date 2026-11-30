// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/random/split_key_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/random/random_key.hpp>
#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/loops/indices/multidimensional_index.hpp>

#include <cstdint>

namespace rexlib
{
namespace cpu
{

namespace
{

struct split_key_kernel
{
	void operator()(
		std::uint64_t *result,
		const std::uint64_t *key,
		const multidimensional_index &index
	) const noexcept
	{
		store(result, derive_key(load(key), index[index.get_rank() - 1]));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	split_key,
	multidimensional_indexed_elementwise_program_builder<
		ops::split_key_operation,
		default_kernel_factory<elementwise_element_adaptor<split_key_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
