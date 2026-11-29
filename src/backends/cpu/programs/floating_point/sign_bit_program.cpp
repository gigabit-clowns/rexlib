// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/floating_point/sign_bit_operation.hpp>

#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <cmath>

namespace rexlib
{
namespace cpu
{

namespace
{

struct sign_bit_kernel
{
	template <typename T>
	void operator()(bool *result, const T *x) const noexcept
	{
		using std::signbit;
		store(result, signbit(load(x)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_ELEMENTWISE_PROGRAM_BUILDER(
	sign_bit,
	ops::sign_bit_operation,
	default_kernel_factory<sign_bit_kernel>
);

} // namespace cpu
} // namespace rexlib
