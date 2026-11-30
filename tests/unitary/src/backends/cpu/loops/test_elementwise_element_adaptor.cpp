// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/indices/linear_index_run.hpp>
#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>

#include <trompeloeil.hpp>

#include <array>
#include <cstddef>
#include <tuple>

using namespace rexlib::cpu;

namespace
{

class mock_element_kernel
{
public:
	MAKE_CONST_MOCK2(compute, void(int *result, const int *value));
	MAKE_CONST_MOCK3(
		compute_at,
		void(int *result, const int *value, std::size_t index)
	);
};

// An element kernel that hands every element to the mock.
class forwarding_kernel
{
public:
	explicit forwarding_kernel(const mock_element_kernel &mock) noexcept
		: m_mock(&mock)
	{
	}

	void operator()(int *result, const int *value) const
	{
		m_mock->compute(result, value);
	}

	void operator()(int *result, const int *value, std::size_t index) const
	{
		m_mock->compute_at(result, value, index);
	}

private:
	const mock_element_kernel *m_mock;
};

// An element kernel that needs no state.
struct doubling_kernel
{
	void operator()(int *result, const int *value) const noexcept
	{
		*result = 2 * *value;
	}
};

} // anonymous namespace

TEST_CASE(
	"elementwise_element_adaptor should invoke the kernel for every element "
	"of a contiguous run",
	"[elementwise_element_adaptor]"
)
{
	std::array<int, 3> result{};
	const std::array<int, 3> value = {{ 1, 2, 3 }};
	const mock_element_kernel mock;
	const auto kernel =
		make_elementwise_element_adaptor(forwarding_kernel(mock));
	trompeloeil::sequence sequence;
	REQUIRE_CALL(mock, compute(&result[0], &value[0])).IN_SEQUENCE(sequence);
	REQUIRE_CALL(mock, compute(&result[1], &value[1])).IN_SEQUENCE(sequence);
	REQUIRE_CALL(mock, compute(&result[2], &value[2])).IN_SEQUENCE(sequence);

	kernel(
		std::make_tuple(result.data(), value.data()),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		3
	);
}

TEST_CASE(
	"elementwise_element_adaptor should step every operand by its own "
	"stride",
	"[elementwise_element_adaptor]"
)
{
	std::array<int, 6> result{};
	const std::array<int, 1> value = {{ 7 }};
	const mock_element_kernel mock;
	const auto kernel =
		make_elementwise_element_adaptor(forwarding_kernel(mock));
	trompeloeil::sequence sequence;
	REQUIRE_CALL(mock, compute(&result[0], &value[0])).IN_SEQUENCE(sequence);
	REQUIRE_CALL(mock, compute(&result[2], &value[0])).IN_SEQUENCE(sequence);
	REQUIRE_CALL(mock, compute(&result[4], &value[0])).IN_SEQUENCE(sequence);

	kernel(
		std::make_tuple(result.data(), value.data()),
		std::make_tuple(std::ptrdiff_t(2), broadcasting_stride_tag()),
		3
	);
}

TEST_CASE(
	"elementwise_element_adaptor should hand the kernel the index of every "
	"element of an index run",
	"[elementwise_element_adaptor]"
)
{
	std::array<int, 2> result{};
	const std::array<int, 2> value = {{ 1, 2 }};
	const mock_element_kernel mock;
	const auto kernel =
		make_elementwise_element_adaptor(forwarding_kernel(mock));
	trompeloeil::sequence sequence;
	REQUIRE_CALL(mock, compute_at(&result[0], &value[0], 10U))
		.IN_SEQUENCE(sequence);
	REQUIRE_CALL(mock, compute_at(&result[1], &value[1], 13U))
		.IN_SEQUENCE(sequence);

	kernel(
		std::make_tuple(result.data(), value.data()),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		2,
		linear_index_run<std::ptrdiff_t>(10, 3)
	);
}

TEST_CASE(
	"elementwise_element_adaptor should invoke nothing for an empty run",
	"[elementwise_element_adaptor]"
)
{
	std::array<int, 1> result{};
	const std::array<int, 1> value{};
	const mock_element_kernel mock;
	const auto kernel =
		make_elementwise_element_adaptor(forwarding_kernel(mock));

	kernel(
		std::make_tuple(result.data(), value.data()),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		0
	);
}

TEST_CASE(
	"elementwise_element_adaptor should wrap a value-initialized kernel "
	"when it is default constructed",
	"[elementwise_element_adaptor]"
)
{
	std::array<int, 2> result{};
	const std::array<int, 2> value = {{ 4, 5 }};
	const elementwise_element_adaptor<doubling_kernel> kernel{};

	kernel(
		std::make_tuple(result.data(), value.data()),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		2
	);

	CHECK( result == std::array<int, 2>{{ 8, 10 }} );
}
