// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/power/power_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/integer_power.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <cmath>
#include <complex>
#include <type_traits>

namespace rexlib
{
namespace cpu
{

namespace
{

struct power_kernel
{
	template <typename T>
	typename std::enable_if<std::is_integral<T>::value, void>::type
	operator()(T *result, const T *x, const T *y) const noexcept
	{
		store(result, integer_power(load(x), load(y)));
	}

	// Also serves float16_t, which load() widens into a type std::pow
	// accepts, and the complex types.
	template <typename T>
	typename std::enable_if<!std::is_integral<T>::value, void>::type
	operator()(T *result, const T *x, const T *y) const noexcept
	{
		using std::pow;
		store(result, pow(load(x), load(y)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	power,
	elementwise_program_builder<
		ops::power_operation,
		default_kernel_factory<elementwise_element_adaptor<power_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
