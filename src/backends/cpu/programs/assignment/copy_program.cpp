// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/assignment/copy_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <backends/cpu/numerical/load_store.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct copy_kernel
{
	template <typename T, typename Q>
	void operator()(T *result, const Q *x) const noexcept
	{
		cast(result, x);
	}
};

// Convertibility is a property of the static types with no
// numerical_type counterpart, so it stays a backend predicate rather than
// being spelled as a domain. Pivot 0 is the destination and pivot 1 the
// source, as copy_operation's converting rule declares them.
template <typename T, typename Q>
struct copy_support : std::is_convertible<Q, T> {};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	copy,
	elementwise_program_builder<
		ops::copy_operation,
		default_kernel_factory<elementwise_element_adaptor<copy_kernel>>,
		copy_support
	>
);

} // namespace cpu
} // namespace rexlib
