// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/arithmetic/sign_operation.hpp>

#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/numerical/sign.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct sign_kernel
{
	template <typename T>
	void operator()(T *result, const T *x) const noexcept
	{
		store(result, sign_of(load(x)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_ELEMENTWISE_PROGRAM_BUILDER(
	sign,
	ops::sign_operation,
	default_kernel_factory<sign_kernel>
);

} // namespace cpu
} // namespace rexlib
