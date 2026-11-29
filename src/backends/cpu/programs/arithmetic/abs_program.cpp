// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/arithmetic/abs_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <complex>
#include <type_traits>

namespace rexlib
{
namespace cpu
{

namespace
{

struct abs_kernel
{
	template <typename T>
	typename std::enable_if<std::is_unsigned<T>::value, void>::type
	operator()(T *result, const T *x) const noexcept
	{
		store(result, load(x));
	}

	template <typename T>
	typename std::enable_if<!std::is_unsigned<T>::value, void>::type
	operator()(T *result, const T *x) const noexcept
	{
		using std::abs;
		store(result, abs(load(x)));
	}

	template <typename T>
	void operator()(T *result, const std::complex<T> *x) const noexcept
	{
		store(result, std::abs(load(x)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	abs,
	elementwise_program_builder<
		ops::abs_operation,
		default_kernel_factory<elementwise_element_adaptor<abs_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
