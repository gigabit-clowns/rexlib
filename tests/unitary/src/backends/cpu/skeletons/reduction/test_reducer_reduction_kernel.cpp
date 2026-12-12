// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/reduction/reducer_reduction_kernel.hpp>
#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/loops/reduction_loop.hpp>

#include <rexlib/backends/portable/programs/reduction/argmin_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/vecdot_reducer.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <type_traits>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

// A reducer without an identity, so that an empty reduction has no answer.
struct maximum_reducer
{
	template <typename Output, typename Input>
	using accumulator_type = Output;

	template <typename A, typename T>
	A lift(T value) const noexcept
	{
		return static_cast<A>(value);
	}

	template <typename A>
	A merge(A accumulator, A other) const noexcept
	{
		return other < accumulator ? accumulator : other;
	}

	template <typename A>
	A finalize(A accumulator, std::size_t /*count*/) const noexcept
	{
		return accumulator;
	}
};

// A reducer whose accumulator is not its output: the mean of integers.
struct mean_reducer
{
	template <typename Output, typename Input>
	using accumulator_type = double;

	template <typename A, typename T>
	A lift(T value) const noexcept
	{
		return static_cast<A>(value);
	}

	template <typename A>
	A merge(A accumulator, A other) const noexcept
	{
		return accumulator + other;
	}

	template <typename A>
	A finalize(A accumulator, std::size_t count) const noexcept
	{
		return accumulator / static_cast<A>(count);
	}
};

using sum_kernel = reducer_reduction_kernel<portable::sum_reducer>;
using maximum_kernel = reducer_reduction_kernel<maximum_reducer>;
using mean_kernel = reducer_reduction_kernel<mean_reducer>;

// Drive the kernel over a run the way run_reduction_loop does: seed from the
// first element, then combine the rest, then finalize.
template <typename Out, typename Kernel, typename T, std::size_t N>
Out fold_over(const Kernel &kernel, const std::array<T, N> &values)
{
	using accumulator_type = typename type_list_element<
		0,
		typename Kernel::template accumulators<
			type_list<Out>,
			type_list<T>
		>::type
	>::type;

	accumulator_type accumulator = accumulator_type();
	kernel.seed(accumulator, &values[0]);
	for (std::size_t i = 1; i < N; ++i)
	{
		kernel.combine(accumulator, &values[i]);
	}

	Out result = Out();
	kernel.finalize(&result, accumulator, N);
	return result;
}

} // anonymous namespace

TEST_CASE(
	"reducer_reduction_kernel keeps the accumulator its reducer names",
	"[reducer_reduction_kernel]"
)
{
	using sum_accumulators = sum_kernel::accumulators<
		type_list<float>,
		type_list<float>
	>::type;
	using mean_accumulators = mean_kernel::accumulators<
		type_list<float>,
		type_list<int>
	>::type;

	STATIC_REQUIRE( type_list_size<sum_accumulators>::value == 1 );
	STATIC_REQUIRE(
		std::is_same<
			typename type_list_element<0, sum_accumulators>::type,
			float
		>::value
	);
	STATIC_REQUIRE(
		std::is_same<
			typename type_list_element<0, mean_accumulators>::type,
			double
		>::value
	);
}

TEST_CASE(
	"reducer_reduction_kernel gives the reducer the types elements are "
	"computed in",
	"[reducer_reduction_kernel]"
)
{
	// Half precision has no arithmetic of its own, so an accumulator over it
	// is widened rather than rounding at every step.
	using accumulators = sum_kernel::accumulators<
		type_list<float16_t>,
		type_list<float16_t>
	>::type;

	STATIC_REQUIRE(
		std::is_same<
			typename type_list_element<0, accumulators>::type,
			typename element_compute_type<float16_t>::type
		>::value
	);
}

TEST_CASE(
	"reducer_reduction_kernel folds a run of elements",
	"[reducer_reduction_kernel]"
)
{
	const std::array<float, 4> values = { 1.0F, 2.0F, 3.0F, 4.0F };
	const std::array<int, 4> integers = { 1, 2, 3, 5 };

	CHECK( fold_over<float>(sum_kernel(), values) == 10.0F );
	CHECK( fold_over<float>(maximum_kernel(), values) == 4.0F );
	CHECK( fold_over<double>(mean_kernel(), integers) == 2.75 );
}

TEST_CASE(
	"reducer_reduction_kernel starts from the first element",
	"[reducer_reduction_kernel]"
)
{
	// Seeding from an identity of zero would give +0.
	const std::array<double, 1> negative_zero = { -0.0 };

	CHECK( std::signbit(fold_over<double>(sum_kernel(), negative_zero)) );
}

TEST_CASE(
	"reducer_reduction_kernel folds complex elements",
	"[reducer_reduction_kernel]"
)
{
	const std::array<std::complex<float>, 3> values = {
		std::complex<float>(1.0F, 2.0F),
		std::complex<float>(-0.5F, 1.0F),
		std::complex<float>(2.0F, -4.0F)
	};

	CHECK(
		fold_over<std::complex<float>>(sum_kernel(), values)
			== std::complex<float>(2.5F, -1.0F)
	);
}

TEST_CASE(
	"reducer_reduction_kernel merges partial accumulators with its reducer",
	"[reducer_reduction_kernel]"
)
{
	const auto kernel = sum_kernel();

	double accumulator = 6.0;
	kernel.merge(accumulator, 4.0);

	CHECK( accumulator == 10.0 );
}

TEST_CASE(
	"reducer_reduction_kernel offers an identity only when its reducer has "
	"one",
	"[reducer_reduction_kernel]"
)
{
	STATIC_REQUIRE(
		has_reduction_identity<sum_kernel, type_list<double>>::value
	);
	STATIC_REQUIRE_FALSE(
		has_reduction_identity<maximum_kernel, type_list<double>>::value
	);
	STATIC_REQUIRE_FALSE(
		has_reduction_identity<
			reducer_reduction_kernel<portable::argmin_reducer>,
			type_list<portable::extremum_location<float>>
		>::value
	);
}

TEST_CASE(
	"reducer_reduction_kernel seeds an empty reduction from the identity",
	"[reducer_reduction_kernel]"
)
{
	const auto kernel = sum_kernel();

	double accumulator = 7.0;
	kernel.identity(accumulator);

	CHECK( accumulator == 0.0 );
}

TEST_CASE(
	"reducer_reduction_kernel hands its reducer the index of each element",
	"[reducer_reduction_kernel]"
)
{
	// A reduced space walked for locality visits its elements out of index
	// order, so the smaller index of a tie may arrive last.
	const auto kernel = reducer_reduction_kernel<portable::argmin_reducer>();
	const std::array<float, 3> values = { 5.0F, 2.0F, 2.0F };

	auto accumulator = portable::extremum_location<float>();
	kernel.seed(accumulator, &values[0], std::size_t(4));
	kernel.combine(accumulator, &values[2], std::size_t(3));
	kernel.combine(accumulator, &values[1], std::size_t(1));

	std::int64_t result = -1;
	kernel.finalize(&result, accumulator, values.size());
	CHECK( result == 1 );
}

TEST_CASE(
	"reducer_reduction_kernel hands its reducer one element of each input",
	"[reducer_reduction_kernel]"
)
{
	// The conjugate of the first input's element times the second's,
	// loaded as the types they are computed in.
	const auto kernel = reducer_reduction_kernel<portable::vecdot_reducer>();
	const std::array<std::complex<float>, 2> left = {
		std::complex<float>(1.0F, 2.0F),
		std::complex<float>(0.0F, 1.0F)
	};
	const std::array<std::complex<float>, 2> right = {
		std::complex<float>(3.0F, 4.0F),
		std::complex<float>(0.0F, 1.0F)
	};

	auto accumulator = std::complex<float>();
	kernel.seed(accumulator, &left[0], &right[0]);
	kernel.combine(accumulator, &left[1], &right[1]);

	std::complex<float> result;
	kernel.finalize(&result, accumulator, left.size());
	// (1 - 2i)(3 + 4i) + (-i)(i) = 11 - 2i + 1.
	CHECK( result == std::complex<float>(12.0F, -2.0F) );
}
