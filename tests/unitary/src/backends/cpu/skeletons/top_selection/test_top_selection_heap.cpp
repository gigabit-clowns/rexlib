// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/top_selection/top_selection_heap.hpp>

#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/backends/portable/numerical/ordering.hpp>

#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

const float not_a_number = std::numeric_limits<float>::quiet_NaN();

struct larger_first
{
	template <typename Value>
	bool operator()(const Value &x, const Value &y) const noexcept
	{
		return portable::exceeds(x, y);
	}
};

using float_heap = top_selection_heap<larger_first, float>;

// Elements laid out with a stride: element i is at the first one plus i
// times the stride.
template <typename Element>
class strided_elements
{
public:
	strided_elements(
		const std::vector<Element> &elements,
		std::ptrdiff_t stride
	)
		: m_storage(elements.size() * get_step(stride))
		, m_stride(stride)
		, m_count(elements.size())
	{
		for (std::size_t i = 0; i < m_count; ++i)
		{
			*get(i) = elements[i];
		}
	}

	Element* get_first()
	{
		return get(0);
	}

	std::ptrdiff_t get_stride() const
	{
		return m_stride;
	}

	std::vector<Element> gather()
	{
		std::vector<Element> result;
		for (std::size_t i = 0; i < m_count; ++i)
		{
			result.push_back(*get(i));
		}
		return result;
	}

private:
	static std::size_t get_step(std::ptrdiff_t stride)
	{
		return static_cast<std::size_t>(stride < 0 ? -stride : stride);
	}

	Element* get(std::size_t position)
	{
		const auto step = get_step(m_stride);
		const auto place = m_stride < 0
			? (m_count - 1 - position) * step
			: position * step;
		return m_storage.data() + place;
	}

	std::vector<Element> m_storage;
	std::ptrdiff_t m_stride;
	std::size_t m_count;
};

std::vector<std::int64_t> count_positions(std::size_t count)
{
	std::vector<std::int64_t> result(count);
	std::iota(result.begin(), result.end(), std::int64_t(0));
	return result;
}

// The positions of the elements, each before the next: the larger value
// first, and the smaller position first among equal values.
std::vector<std::int64_t> order_positions(const std::vector<float> &elements)
{
	auto result = count_positions(elements.size());
	std::stable_sort(
		result.begin(),
		result.end(),
		[&elements] (std::int64_t left, std::int64_t right)
		{
			return portable::exceeds(
				elements[static_cast<std::size_t>(left)],
				elements[static_cast<std::size_t>(right)]
			);
		}
	);
	return result;
}

bool is_same(float x, float y)
{
	return (std::isnan(x) && std::isnan(y)) || x == y;
}

// Check that the values are those of the elements at the positions.
void check_values(
	const std::vector<float> &values,
	const std::vector<std::int64_t> &positions,
	const std::vector<float> &elements
)
{
	REQUIRE( values.size() == positions.size() );
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		const auto position = static_cast<std::size_t>(positions[i]);
		CHECK( is_same(values[i], elements[position]) );
	}
}

const std::vector<float> mixed_elements = {
	3.0F, 1.0F, 4.0F, 1.0F, 5.0F, 9.0F, 2.0F, 6.0F, 5.0F, 3.0F, 5.0F,
	not_a_number, -0.0F, 0.0F, 9.0F, not_a_number, -7.5F
};

} // anonymous namespace

TEST_CASE(
	"top_selection_heap should put first the element every other goes "
	"before",
	"[top_selection_heap]"
)
{
	std::vector<float> values = { 3.0F, 1.0F, 4.0F, 1.0F, 5.0F, 9.0F };
	auto positions = count_positions(values.size());
	float_heap heap(
		larger_first(),
		values.data(),
		1,
		positions.data(),
		1,
		values.size()
	);

	heap.build();

	// Of the two smallest values, the one at the larger position.
	CHECK( values[0] == 1.0F );
	CHECK( positions[0] == 3 );
}

TEST_CASE(
	"top_selection_heap should sort its elements, each before the next",
	"[top_selection_heap]"
)
{
	const auto value_stride =
		GENERATE(std::ptrdiff_t(1), std::ptrdiff_t(3), std::ptrdiff_t(-2));
	const auto index_stride =
		GENERATE(std::ptrdiff_t(1), std::ptrdiff_t(2), std::ptrdiff_t(-1));
	const auto count = GENERATE(
		std::size_t(1),
		std::size_t(2),
		std::size_t(7),
		mixed_elements.size()
	);
	const std::vector<float> elements(
		mixed_elements.begin(),
		mixed_elements.begin() + static_cast<std::ptrdiff_t>(count)
	);
	strided_elements<float> values(elements, value_stride);
	strided_elements<std::int64_t> positions(
		count_positions(count),
		index_stride
	);
	float_heap heap(
		larger_first(),
		values.get_first(),
		value_stride,
		positions.get_first(),
		index_stride,
		count
	);

	heap.build();
	heap.sort();

	const auto sorted = positions.gather();
	CHECK( sorted == order_positions(elements) );
	check_values(values.gather(), sorted, elements);
}

TEST_CASE(
	"top_selection_heap should keep the elements that go before the others "
	"when the worst is replaced by every element that goes before it",
	"[top_selection_heap]"
)
{
	const auto count = GENERATE(
		std::size_t(1),
		std::size_t(2),
		std::size_t(5),
		mixed_elements.size()
	);
	const auto stride = GENERATE(std::ptrdiff_t(1), std::ptrdiff_t(-3));
	const std::vector<float> first(
		mixed_elements.begin(),
		mixed_elements.begin() + static_cast<std::ptrdiff_t>(count)
	);
	strided_elements<float> values(first, stride);
	strided_elements<std::int64_t> positions(count_positions(count), stride);
	float_heap heap(
		larger_first(),
		values.get_first(),
		stride,
		positions.get_first(),
		stride,
		count
	);

	heap.build();
	for (auto i = count; i < mixed_elements.size(); ++i)
	{
		if (portable::exceeds(mixed_elements[i], *values.get_first()))
		{
			heap.replace_worst(
				mixed_elements[i],
				static_cast<std::int64_t>(i)
			);
		}
	}
	heap.sort();

	auto expected = order_positions(mixed_elements);
	expected.resize(count);
	const auto kept = positions.gather();
	CHECK( kept == expected );
	check_values(values.gather(), kept, mixed_elements);
}

TEST_CASE(
	"top_selection_heap should keep the elements that go before the others "
	"when it is offered every element in any order",
	"[top_selection_heap]"
)
{
	const auto count = GENERATE(
		std::size_t(1),
		std::size_t(2),
		std::size_t(5),
		mixed_elements.size()
	);
	const auto stride = GENERATE(std::ptrdiff_t(1), std::ptrdiff_t(-3));
	const std::vector<float> first(
		mixed_elements.begin(),
		mixed_elements.begin() + static_cast<std::ptrdiff_t>(count)
	);
	strided_elements<float> values(first, stride);
	strided_elements<std::int64_t> positions(count_positions(count), stride);
	float_heap heap(
		larger_first(),
		values.get_first(),
		stride,
		positions.get_first(),
		stride,
		count
	);

	// The later elements are offered first.
	heap.build();
	for (auto i = mixed_elements.size(); i > count; --i)
	{
		heap.offer(mixed_elements[i - 1], static_cast<std::int64_t>(i - 1));
	}
	heap.sort();

	auto expected = order_positions(mixed_elements);
	expected.resize(count);
	const auto kept = positions.gather();
	CHECK( kept == expected );
	check_values(values.gather(), kept, mixed_elements);
}

TEST_CASE(
	"top_selection_heap should keep an element offered only when it goes "
	"before the worst one kept",
	"[top_selection_heap]"
)
{
	std::vector<float> values = { 4.0F, 2.0F, 6.0F };
	std::vector<std::int64_t> positions = { 10, 20, 30 };
	float_heap heap(
		larger_first(),
		values.data(),
		1,
		positions.data(),
		1,
		values.size()
	);
	heap.build();

	SECTION( "a smaller value" )
	{
		CHECK_FALSE( heap.offer(1.0F, 0) );
	}

	SECTION( "the same value at a larger position" )
	{
		CHECK_FALSE( heap.offer(2.0F, 21) );
	}

	SECTION( "the same value at a smaller position" )
	{
		CHECK( heap.offer(2.0F, 19) );

		CHECK( values[0] == 2.0F );
		CHECK( positions[0] == 19 );
	}

	SECTION( "a larger value" )
	{
		CHECK( heap.offer(5.0F, 40) );

		CHECK( values[0] == 4.0F );
		CHECK( positions[0] == 10 );
	}
}

TEST_CASE(
	"top_selection_heap should compare half precision values in the type "
	"they are computed in",
	"[top_selection_heap]"
)
{
	std::vector<float16_t> values = {
		float16_t(0.5F),
		float16_t(-2.0F),
		float16_t(8.0F),
		float16_t(0.5F),
		float16_t(1.25F)
	};
	auto positions = count_positions(values.size());
	top_selection_heap<larger_first, float16_t> heap(
		larger_first(),
		values.data(),
		1,
		positions.data(),
		1,
		values.size()
	);

	heap.build();
	heap.sort();

	CHECK( positions == std::vector<std::int64_t>{ 2, 4, 0, 3, 1 } );
	CHECK( load(&values[0]) == 8.0F );
	CHECK( load(&values[4]) == -2.0F );
}

TEST_CASE(
	"top_selection_heap should do nothing when it keeps no element",
	"[top_selection_heap]"
)
{
	float_heap heap(larger_first(), nullptr, 1, nullptr, 1, 0);

	heap.build();
	heap.replace_worst(1.0F, 0);
	heap.sort();

	CHECK_FALSE( heap.offer(1.0F, 0) );
}
