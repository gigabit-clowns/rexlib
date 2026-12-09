// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <programs/assignment/copy/copy_plan.hpp>
#include <hardware/device_memory_resource.hpp>
#include <hardware/pinned_memory_resource.hpp>

#include "../../../hardware/caching_allocator/mock/mock_memory_resource.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace rexlib;

namespace
{

strided_layout make_contiguous(std::vector<std::size_t> extents)
{
	return strided_layout::make_contiguous_layout(make_span(extents));
}

/// Every other column of a 4 x 6 matrix.
strided_layout make_strided()
{
	const std::array<dynamic_subscript, 2> subscripts = {
		dynamic_subscript(slice(0, 4, 1)),
		dynamic_subscript(slice(0, 3, 2))
	};
	return make_contiguous({ 4, 6 }).apply_subscripts(make_span(subscripts));
}

/// The memory of the operands a copy can be handed.
class copy_plan_fixture
{
public:
	copy_plan_fixture()
		: m_device(0)
		, m_pageable_kind(
			NAMED_ALLOW_CALL(m_pageable, get_kind())
				.RETURN(memory_resource_kind::host)
		)
	{
	}

protected:
	operand_descriptor on_device(
		strided_layout layout,
		numerical_type type = numerical_type::float32
	) const
	{
		return operand_descriptor(std::move(layout), type, &m_device);
	}

	operand_descriptor in_pageable(
		strided_layout layout,
		numerical_type type = numerical_type::float32
	) const
	{
		return operand_descriptor(std::move(layout), type, &m_pageable);
	}

	static operand_descriptor in_pinned(
		strided_layout layout,
		numerical_type type = numerical_type::float32
	)
	{
		return operand_descriptor(
			std::move(layout),
			type,
			&cuda::pinned_memory_resource::get()
		);
	}

private:
	cuda::device_memory_resource m_device;
	cuda::mock_memory_resource m_pageable;
	std::unique_ptr<trompeloeil::expectation> m_pageable_kind;
};

} // anonymous namespace

TEST_CASE_METHOD(
	copy_plan_fixture,
	"a copy_plan should do nothing without elements",
	"[copy_plan]"
)
{
	const cuda::copy_plan plan(
		in_pageable(make_contiguous({ 0, 3 }), numerical_type::int8),
		on_device(make_contiguous({ 0, 3 }))
	);

	CHECK( plan.get_strategy() == cuda::copy_strategy::nothing );
	CHECK( plan.get_scratch_requirements().empty() );
}

TEST_CASE_METHOD(
	copy_plan_fixture,
	"a copy_plan should have the driver copy dense elements of one type",
	"[copy_plan]"
)
{
	SECTION( "between devices' memory" )
	{
		const cuda::copy_plan plan(
			on_device(make_contiguous({ 4, 5 })),
			on_device(make_contiguous({ 4, 5 }))
		);

		CHECK( plan.get_strategy() == cuda::copy_strategy::memory_copy );
	}

	SECTION( "from pageable memory" )
	{
		const cuda::copy_plan plan(
			on_device(make_contiguous({ 4, 5 })),
			in_pageable(make_contiguous({ 4, 5 }))
		);

		CHECK( plan.get_strategy() == cuda::copy_strategy::memory_copy );
		CHECK( plan.get_scratch_requirements().empty() );
		CHECK_THROWS_AS( plan.get_kernel_layout(), std::logic_error );
	}

	SECTION( "a scalar" )
	{
		const cuda::copy_plan plan(
			in_pageable(make_contiguous({})),
			on_device(make_contiguous({}))
		);

		CHECK( plan.get_strategy() == cuda::copy_strategy::memory_copy );
	}
}

TEST_CASE_METHOD(
	copy_plan_fixture,
	"a copy_plan should have the host copy between host memory of one type",
	"[copy_plan]"
)
{
	SECTION( "pageable to page locked" )
	{
		const cuda::copy_plan plan(
			in_pinned(make_strided()),
			in_pageable(make_contiguous({ 4, 3 }))
		);

		CHECK( plan.get_strategy() == cuda::copy_strategy::host_copy );
		CHECK( plan.get_scratch_requirements().empty() );
	}

	SECTION( "pageable to pageable" )
	{
		const cuda::copy_plan plan(
			in_pageable(make_contiguous({ 4, 3 })),
			in_pageable(make_strided())
		);

		CHECK( plan.get_strategy() == cuda::copy_strategy::host_copy );
	}
}

TEST_CASE_METHOD(
	copy_plan_fixture,
	"a copy_plan should have the kernel copy the rest",
	"[copy_plan]"
)
{
	SECTION( "converting in the device's memory" )
	{
		const cuda::copy_plan plan(
			on_device(make_contiguous({ 4, 5 }), numerical_type::float64),
			on_device(make_contiguous({ 4, 5 }), numerical_type::int16)
		);

		REQUIRE( plan.get_strategy() == cuda::copy_strategy::kernel );
		CHECK_FALSE( plan.stages_source() );
		CHECK_FALSE( plan.stages_destination() );
		CHECK( plan.get_scratch_requirements().empty() );
		CHECK_THROWS_AS( plan.get_gather_layout(), std::logic_error );
		CHECK_THROWS_AS( plan.get_scatter_layout(), std::logic_error );
	}

	SECTION( "strided in the device's memory" )
	{
		const cuda::copy_plan plan(
			on_device(make_contiguous({ 4, 3 })),
			on_device(make_strided())
		);

		CHECK( plan.get_strategy() == cuda::copy_strategy::kernel );
	}

	SECTION( "a broadcast source" )
	{
		const std::array<std::size_t, 2> extents = { 4, 5 };
		const cuda::copy_plan plan(
			on_device(make_contiguous({ 4, 5 })),
			on_device(
				make_contiguous({ 5 }).broadcast_to(make_span(extents))
			)
		);

		CHECK( plan.get_strategy() == cuda::copy_strategy::kernel );
	}
}

TEST_CASE_METHOD(
	copy_plan_fixture,
	"a copy_plan should stage the sides the device does not reach",
	"[copy_plan]"
)
{
	SECTION( "a pageable source gathered before" )
	{
		const cuda::copy_plan plan(
			on_device(make_strided(), numerical_type::int32),
			in_pageable(make_contiguous({ 4, 3 }), numerical_type::int32)
		);

		REQUIRE( plan.get_strategy() == cuda::copy_strategy::kernel );
		CHECK( plan.stages_source() );
		CHECK_FALSE( plan.stages_destination() );
		REQUIRE( plan.get_scratch_requirements().size() == 1 );

		const auto &requirement = plan.get_scratch_requirements()[0];
		CHECK( requirement.get_size() == 12 * 4 );
		CHECK( requirement.get_affinity() == memory_resource_affinity::host );
		CHECK( requirement.get_alignment() >= 16 );

		// The kernel reads the scratch densely, as the gather wrote it.
		CHECK( plan.get_kernel_layout().compute_offset(1, 0) == 0 );
		CHECK( plan.get_gather_layout().compute_offset(0, 0) == 0 );
	}

	SECTION( "a pageable destination scattered after" )
	{
		const cuda::copy_plan plan(
			in_pageable(make_contiguous({ 4, 5 }), numerical_type::float64),
			on_device(make_contiguous({ 4, 5 }), numerical_type::uint8)
		);

		REQUIRE( plan.get_strategy() == cuda::copy_strategy::kernel );
		CHECK_FALSE( plan.stages_source() );
		CHECK( plan.stages_destination() );
		REQUIRE( plan.get_scratch_requirements().size() == 1 );
		CHECK( plan.get_scratch_requirements()[0].get_size() == 20 * 8 );
	}

	SECTION( "both sides, the source's scratch first" )
	{
		const cuda::copy_plan plan(
			in_pageable(make_contiguous({ 4, 5 }), numerical_type::float64),
			in_pageable(make_contiguous({ 4, 5 }), numerical_type::int16)
		);

		REQUIRE( plan.get_strategy() == cuda::copy_strategy::kernel );
		CHECK( plan.stages_source() );
		CHECK( plan.stages_destination() );
		REQUIRE( plan.get_scratch_requirements().size() == 2 );
		CHECK( plan.get_scratch_requirements()[0].get_size() == 20 * 2 );
		CHECK( plan.get_scratch_requirements()[1].get_size() == 20 * 8 );
	}
}
