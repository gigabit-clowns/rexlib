// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/elementwise/elementary_kernel_factory.hpp>

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <tuple>
#include <type_traits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

struct some_operation
{
};

struct other_kernel
{
};

using exp_function = std::integral_constant<
	unary_elementary_function,
	unary_elementary_function::exp
>;

using atan2_function = std::integral_constant<
	binary_elementary_function,
	binary_elementary_function::atan2
>;

template <typename Function, typename T>
using kernel_type = decltype(
	elementary_kernel_factory<Function, other_kernel>()(
		some_operation(),
		type_list<T>(),
		type_list<T>()
	)
);

} // anonymous namespace

TEST_CASE(
	"elementary_kernel_factory should make the kernel given for the types "
	"that are not evaluated in vector form",
	"[elementary_kernel_factory]"
)
{
	STATIC_CHECK(
		std::is_same<kernel_type<exp_function, float16_t>, other_kernel>::value
	);
	STATIC_CHECK(
		std::is_same<
			kernel_type<exp_function, std::complex<float>>,
			other_kernel
		>::value
	);
	STATIC_CHECK_FALSE(
		std::is_same<kernel_type<exp_function, float>, other_kernel>::value
	);
	STATIC_CHECK_FALSE(
		std::is_same<kernel_type<exp_function, double>, other_kernel>::value
	);
}

TEMPLATE_TEST_CASE(
	"elementary_kernel_factory should make a kernel of the function, with "
	"the same results whatever the strides",
	"[elementary_kernel_factory]",
	float,
	double
)
{
	const std::size_t count = 90;
	std::vector<TestType> y(2 * count);
	std::vector<TestType> x(2 * count);
	for (std::size_t i = 0; i < 2 * count; ++i)
	{
		y[i] = static_cast<TestType>(0.3) + static_cast<TestType>(i);
		x[i] = static_cast<TestType>(50) - static_cast<TestType>(i);
	}
	const TestType *first = y.data();
	const TestType *second = x.data();

	const auto kernel =
		elementary_kernel_factory<atan2_function, other_kernel>()(
			some_operation(),
			type_list<TestType>(),
			type_list<TestType, TestType>()
		);
	const contiguous_stride_tag contiguous;
	std::vector<TestType> results(2 * count);
	kernel(
		std::make_tuple(results.data(), first, second),
		std::make_tuple(contiguous, contiguous, contiguous),
		2 * count
	);
	std::vector<TestType> alternate(count);
	kernel(
		std::make_tuple(alternate.data(), first, second),
		std::make_tuple(contiguous, std::ptrdiff_t(2), std::ptrdiff_t(2)),
		count
	);

	for (std::size_t i = 0; i < 2 * count; ++i)
	{
		const auto expected = std::atan2(double(y[i]), double(x[i]));
		const auto tolerance =
			4.0 * double(std::numeric_limits<TestType>::epsilon());
		CHECK( std::abs(double(results[i]) - expected) <= tolerance * 2 );
	}
	for (std::size_t i = 0; i < count; ++i)
	{
		CHECK( alternate[i] == results[2 * i] );
	}
}
