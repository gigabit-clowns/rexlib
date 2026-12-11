// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/reduce_map/reduce_map_loop_functor.hpp>

#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>
#include <backends/cpu/skeletons/reduce_map/reduce_map_layout_plan.hpp>
#include <backends/cpu/skeletons/reduction/reducer_reduction_kernel.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include "../../hardware/mock/serial_pool.hpp"

#include <array>
#include <cstddef>
#include <tuple>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

// Divides an element by the total of its block.
class block_share
{
public:
	void operator()(
		float *share,
		const float *value,
		const float *total
	) const noexcept
	{
		*share = *value / *total;
	}
};

using total_kernel =
	reduction_element_adaptor<reducer_reduction_kernel<portable::sum_reducer>>;
using share_kernel = elementwise_element_adaptor<block_share>;
using share_functor = reduce_map_loop_functor<
	total_kernel,
	share_kernel,
	float,
	type_list<float>,
	type_list<float>
>;

// The shares of two rows of three elements along a set of axes, written to
// a given place.
void compute_shares(
	const std::vector<std::size_t> &axes,
	float *shares,
	const float *values,
	std::vector<float> &totals,
	thread_pool &pool
)
{
	const std::array<std::size_t, 2> extents = {{ 2, 3 }};
	const std::array<operand_descriptor, 1> operands = {{
		operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			numerical_type::float32,
			nullptr
		)
	}};
	reduce_map_layout_plan plan(
		make_span(operands),
		make_span(operands),
		make_span(axes)
	);
	totals.assign(plan.get_block_count(), -1.0F);

	const share_functor functor(
		total_kernel(),
		share_kernel(),
		std::move(plan)
	);
	functor(
		std::make_tuple(shares),
		std::make_tuple(values),
		std::make_tuple(totals.data()),
		pool
	);
}

} // anonymous namespace

TEST_CASE(
	"reduce_map_loop_functor should map every element with the statistics "
	"of its block",
	"[reduce_map_loop_functor]"
)
{
	const std::vector<float> values = { 1, 1, 2, 2, 6, 8 };
	std::vector<float> shares(values.size(), -1.0F);
	std::vector<float> totals;
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	SECTION( "along the rows" )
	{
		compute_shares({ 1 }, shares.data(), values.data(), totals, pool);

		CHECK( totals == std::vector<float>{ 4, 16 } );
		CHECK(
			shares ==
			std::vector<float>{ 0.25F, 0.25F, 0.5F, 0.125F, 0.375F, 0.5F }
		);
	}

	SECTION( "along the columns" )
	{
		compute_shares({ 0 }, shares.data(), values.data(), totals, pool);

		CHECK( totals == std::vector<float>{ 3, 7, 10 } );
		CHECK( shares[0] == 1.0F / 3.0F );
		CHECK( shares[1] == 1.0F / 7.0F );
		CHECK( shares[2] == 0.2F );
		CHECK( shares[3] == 2.0F / 3.0F );
		CHECK( shares[4] == 6.0F / 7.0F );
		CHECK( shares[5] == 0.8F );
	}

	SECTION( "along every axis" )
	{
		compute_shares({ 0, 1 }, shares.data(), values.data(), totals, pool);

		CHECK( totals == std::vector<float>{ 20 } );
		CHECK(
			shares ==
			std::vector<float>{ 0.05F, 0.05F, 0.1F, 0.1F, 0.3F, 0.4F }
		);
	}

	SECTION( "along no axis" )
	{
		compute_shares({}, shares.data(), values.data(), totals, pool);

		CHECK( totals == values );
		CHECK( shares == std::vector<float>(values.size(), 1.0F) );
	}
}

TEST_CASE(
	"reduce_map_loop_functor should finish the reduction before it writes "
	"an output",
	"[reduce_map_loop_functor]"
)
{
	std::vector<float> values = { 1, 1, 2, 2, 6, 8 };
	std::vector<float> totals;

	compute_shares(
		{ 1 },
		values.data(),
		values.data(),
		totals,
		*get_serial_pool()
	);

	CHECK(
		values ==
		std::vector<float>{ 0.25F, 0.25F, 0.5F, 0.125F, 0.375F, 0.5F }
	);
}
