// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/loops/indices/element_index.hpp>

#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/indices/linear_index_run.hpp>
#include <backends/cpu/loops/layouts/index_operands.hpp>

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/span.hpp>

#include <trompeloeil.hpp>

#include <array>
#include <cstddef>
#include <type_traits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

// A layout of one operand over the extents, followed by the index operands
// of an indexing.
template <typename Indexing>
joint_layout make_indexed_layout(
	const std::vector<std::size_t> &extents,
	const std::vector<std::ptrdiff_t> &strides,
	Indexing indexing
)
{
	joint_layout_builder builder;
	builder.set_extents(make_span(extents));
	builder.add_operand(make_span(extents), make_span(strides), 0);
	add_index_operands(builder, make_span(extents), indexing);
	return builder.build({});
}

class mock_callable
{
public:
	MAKE_CONST_MOCK2(call, void(int first, int second));
	MAKE_CONST_MOCK3(
		call_with_index,
		void(int first, int second, std::size_t index)
	);
};

// A callable that hands its arguments to the mock.
class forwarding_callable
{
public:
	explicit forwarding_callable(const mock_callable &mock) noexcept
		: m_mock(&mock)
	{
	}

	void operator()(int first, int second) const
	{
		m_mock->call(first, second);
	}

	void operator()(int first, int second, std::size_t index) const
	{
		m_mock->call_with_index(first, second, index);
	}

private:
	const mock_callable *m_mock;
};

} // anonymous namespace

TEST_CASE(
	"dispatch_index_run should hand out no index run for no index",
	"[element_index]"
)
{
	const auto layout = make_indexed_layout({ 4 }, { 1 }, no_index_tag());

	const auto handed = dispatch_index_run(
		[] (no_index_tag) { return true; },
		layout,
		1,
		no_index_tag()
	);

	CHECK( handed );
}

TEST_CASE(
	"dispatch_index_run should hand out the run of a linear index along "
	"the innermost axis",
	"[element_index]"
)
{
	const auto layout =
		make_indexed_layout({ 4, 3 }, { 1, 4 }, linear_index_tag());

	const auto second = dispatch_index_run(
		[] (const auto &run)
		{
			return get_kernel_index(advance_index_run(run, 1));
		},
		layout,
		1,
		linear_index_tag()
	);

	// The first axis is the innermost one, and one step along it moves the
	// row-major index by the extent of the second axis.
	CHECK( second == 3 );
}

TEST_CASE(
	"advance_index_run and get_kernel_index should leave no index as it is",
	"[element_index]"
)
{
	STATIC_CHECK(
		std::is_same<
			decltype(get_kernel_index(advance_index_run(no_index_tag(), 3))),
			no_index_tag
		>::value
	);
}

TEST_CASE(
	"rebase_index_run should place a linear index run at the offset of a "
	"cursor",
	"[element_index]"
)
{
	const linear_index_run<std::ptrdiff_t> run(0, 1);
	const std::array<std::ptrdiff_t, 1> offsets = {{ 12 }};

	const auto placed = rebase_index_run(run, offsets.data());

	CHECK( get_kernel_index(placed) == 12 );
	CHECK( get_kernel_index(advance_index_run(placed, 2)) == 14 );
}

TEST_CASE(
	"invoke_with_index should hand a callable an index after its arguments",
	"[element_index]"
)
{
	const mock_callable mock;
	REQUIRE_CALL(mock, call_with_index(1, 2, 100U));

	invoke_with_index(forwarding_callable(mock), std::size_t(100), 1, 2);
}

TEST_CASE(
	"invoke_with_index should hand a callable its arguments alone for no "
	"index",
	"[element_index]"
)
{
	const mock_callable mock;
	REQUIRE_CALL(mock, call(1, 2));

	invoke_with_index(forwarding_callable(mock), no_index_tag(), 1, 2);
}
