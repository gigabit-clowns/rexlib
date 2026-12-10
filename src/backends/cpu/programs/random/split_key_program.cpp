// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/random/split_key_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/loops/indices/multidimensional_index.hpp>

#include <rexlib/backends/portable/programs/random/fold_in_key_functor.hpp>

#include <cstdint>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief Derives the key of an element from its position along the last
 * axis.
 *
 * It is the function of `fold_in_key` for that position. Reading the
 * position off the index of the element is this backend's own.
 */
struct split_key_kernel
{
	void operator()(
		std::uint64_t *result,
		const std::uint64_t *key,
		const multidimensional_index &index
	) const noexcept
	{
		const auto position = index[index.get_rank() - 1];
		store(result, portable::fold_in_key_functor()(load(key), position));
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
