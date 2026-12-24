// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/reduction/exponential_sum_kernel_factory.hpp>

#include <backends/cpu/skeletons/reduction/reducer_reduction_kernel.hpp>

#include <rexlib/backends/portable/programs/reduction/logsumexp_reducer.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <type_traits>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

struct some_operation
{
};

struct sum_kernel
	: reducer_reduction_kernel<portable::logsumexp_reducer>
{
};

template <typename T>
using kernel_type = decltype(
	exponential_sum_kernel_factory<sum_kernel>()(
		some_operation(),
		type_list<T>(),
		type_list<T>()
	)
);

} // anonymous namespace

TEST_CASE(
	"exponential_sum_kernel_factory should make the kernel of the type the "
	"input is computed in",
	"[exponential_sum_kernel_factory]"
)
{
	STATIC_CHECK(
		std::is_same<
			kernel_type<double>,
			exponential_sum_run_kernel<sum_kernel, double>
		>::value
	);
	STATIC_CHECK(
		std::is_same<
			kernel_type<float16_t>,
			exponential_sum_run_kernel<sum_kernel, float>
		>::value
	);
}
