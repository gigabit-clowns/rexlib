// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>

#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <complex>
#include <cstddef>
#include <cstdint>
#include <tuple>
#include <utility>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

// One output from one input.
struct twice_functor
{
	template <typename T>
	T operator()(T x) const noexcept
	{
		return static_cast<T>(x + x);
	}
};

// One output from two inputs of different types.
struct scaled_functor
{
	double operator()(std::int32_t x, double scale) const noexcept
	{
		return x * scale;
	}
};

// One output of a type that is not the type of its input.
struct real_part_functor
{
	template <typename T>
	T operator()(const std::complex<T> &x) const noexcept
	{
		return x.real();
	}
};

// Two outputs.
struct quotient_and_remainder_functor
{
	template <typename T>
	std::pair<T, T> operator()(T x, T y) const noexcept
	{
		return std::make_pair(static_cast<T>(x / y), static_cast<T>(x % y));
	}
};

// Three outputs, each of a type of its own.
struct sum_difference_and_order_functor
{
	std::tuple<std::int64_t, float, bool>
	operator()(std::int16_t x, std::int16_t y) const noexcept
	{
		return std::make_tuple(
			std::int64_t(x) + y,
			static_cast<float>(x - y),
			x < y
		);
	}
};

// Computes in float only, which is what half precision is loaded as.
struct halved_float_functor
{
	float operator()(float x) const noexcept
	{
		return x / 2.0F;
	}
};

// No input.
struct seven_functor
{
	std::int32_t operator()() const noexcept
	{
		return 7;
	}
};

// Holds a parameter of its operation.
class offset_functor
{
public:
	explicit offset_functor(std::int32_t offset) noexcept
		: m_offset(offset)
	{
	}

	std::int32_t operator()(std::int32_t x) const noexcept
	{
		return x + m_offset;
	}

private:
	std::int32_t m_offset;
};

// Takes the index of the element, and no input.
struct tenfold_index_functor
{
	std::int64_t operator()(std::size_t index) const noexcept
	{
		return static_cast<std::int64_t>(index) * 10;
	}
};

// Takes the index of the element after its inputs.
struct weighted_index_functor
{
	double operator()(
		float x,
		double weight,
		std::size_t index
	) const noexcept
	{
		return x + weight * static_cast<double>(index);
	}
};

} // anonymous namespace

TEST_CASE(
	"functor_elementwise_kernel should store what the functor returns "
	"for an input",
	"[functor_elementwise_kernel]"
)
{
	const auto kernel = functor_elementwise_kernel<twice_functor>();
	const std::int32_t x = 21;
	std::int32_t result = 0;

	kernel(&result, &x);

	CHECK( result == 42 );
}

TEST_CASE(
	"functor_elementwise_kernel should pass every input in its order",
	"[functor_elementwise_kernel]"
)
{
	const auto kernel = functor_elementwise_kernel<scaled_functor>();
	const std::int32_t x = 6;
	const double scale = 0.25;
	double result = 0.0;

	kernel(&result, &x, &scale);

	CHECK( result == 1.5 );
}

TEST_CASE(
	"functor_elementwise_kernel should store an output of another type "
	"than its input",
	"[functor_elementwise_kernel]"
)
{
	const auto kernel = functor_elementwise_kernel<real_part_functor>();
	const std::complex<double> x(3.0, -4.0);
	double result = 0.0;

	kernel(&result, &x);

	CHECK( result == 3.0 );
}

TEST_CASE(
	"functor_elementwise_kernel should store a functor without inputs",
	"[functor_elementwise_kernel]"
)
{
	const auto kernel = functor_elementwise_kernel<seven_functor>();
	std::int32_t result = 0;

	kernel(&result);

	CHECK( result == 7 );
}

TEST_CASE(
	"functor_elementwise_kernel should store each element of a pair in "
	"its output",
	"[functor_elementwise_kernel]"
)
{
	const auto kernel =
		functor_elementwise_kernel<quotient_and_remainder_functor>();
	const std::int32_t x = 17;
	const std::int32_t y = 5;
	std::int32_t quotient = 0;
	std::int32_t remainder = 0;

	kernel(&quotient, &remainder, &x, &y);

	CHECK( quotient == 3 );
	CHECK( remainder == 2 );
}

TEST_CASE(
	"functor_elementwise_kernel should store each element of a tuple in "
	"its output",
	"[functor_elementwise_kernel]"
)
{
	const auto kernel =
		functor_elementwise_kernel<sum_difference_and_order_functor>();
	const std::int16_t x = 3;
	const std::int16_t y = 10;
	std::int64_t sum = 0;
	float difference = 0.0F;
	bool order = false;

	kernel(&sum, &difference, &order, &x, &y);

	CHECK( sum == 13 );
	CHECK( difference == -7.0F );
	CHECK( order );
}

TEST_CASE(
	"functor_elementwise_kernel should load every input before it stores "
	"an output",
	"[functor_elementwise_kernel]"
)
{
	const auto kernel =
		functor_elementwise_kernel<quotient_and_remainder_functor>();

	SECTION( "with each output on the input of its position" )
	{
		std::int32_t x = 17;
		std::int32_t y = 5;
		const std::int32_t *first = &x;
		const std::int32_t *second = &y;

		kernel(&x, &y, first, second);

		CHECK( x == 3 );
		CHECK( y == 2 );
	}

	SECTION( "with each output on the other input" )
	{
		std::int32_t x = 17;
		std::int32_t y = 5;
		const std::int32_t *first = &x;
		const std::int32_t *second = &y;

		kernel(&y, &x, first, second);

		CHECK( y == 3 );
		CHECK( x == 2 );
	}
}

TEST_CASE(
	"functor_elementwise_kernel should compute half precision in single "
	"precision",
	"[functor_elementwise_kernel]"
)
{
	const auto kernel = functor_elementwise_kernel<halved_float_functor>();
	const float16_t x(3.0F);
	float16_t result(0.0F);

	kernel(&result, &x);

	CHECK( static_cast<float>(result) == 1.5F );
}

TEST_CASE(
	"functor_elementwise_kernel should compute with the functor it is "
	"given",
	"[functor_elementwise_kernel]"
)
{
	const functor_elementwise_kernel<offset_functor> kernel(
		offset_functor(100)
	);
	const std::int32_t x = 5;
	std::int32_t result = 0;

	kernel(&result, &x);

	CHECK( result == 105 );
}

TEST_CASE(
	"functor_elementwise_kernel should pass the index of the element to a "
	"functor without inputs",
	"[functor_elementwise_kernel]"
)
{
	const auto kernel = functor_elementwise_kernel<tenfold_index_functor>();
	std::int64_t result = 0;

	kernel(&result, std::size_t(4));

	CHECK( result == 40 );
}

TEST_CASE(
	"functor_elementwise_kernel should pass the index of the element "
	"after the inputs",
	"[functor_elementwise_kernel]"
)
{
	const auto kernel = functor_elementwise_kernel<weighted_index_functor>();
	const float16_t x(1.5F);
	const double weight = 0.25;
	double result = 0.0;

	kernel(&result, &x, &weight, std::size_t(6));

	CHECK( result == 3.0 );
}
