// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/logical/is_nan_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <cmath>
#include <complex>

namespace rexlib
{
namespace cpu
{

namespace
{

struct is_nan_kernel
{
	template <typename T>
	void operator()(bool *result, const T *x) const noexcept
	{
		using std::isnan;
		store(result, isnan(load(x)));
	}

	template <typename T>
	void operator()(bool *result, const std::complex<T> *x) const noexcept
	{
		using std::isnan;

		const auto value = load(x);
		store(result, isnan(value.real()) || isnan(value.imag()));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	is_nan,
	elementwise_program_builder<
		ops::is_nan_operation,
		default_kernel_factory<elementwise_element_adaptor<is_nan_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
