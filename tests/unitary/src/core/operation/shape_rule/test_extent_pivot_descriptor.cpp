// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/operation/shape_rule/extent_pivot_descriptor.hpp>

#include <rexlib/core/operation/shape_rule/positive_extent_domain.hpp>

using namespace rexlib;

TEST_CASE(
	"extent_pivot_descriptor should store its source and domain",
	"[extent_pivot_descriptor]"
)
{
	const extent_pivot_descriptor descriptor(
		extent_pivot_source::operation,
		make_extent_domain<positive_extent_domain>()
	);
	CHECK( descriptor.get_source() == extent_pivot_source::operation );
	CHECK_FALSE( descriptor.get_domain().contains(0) );
	CHECK( descriptor.get_domain().contains(2) );
}

TEST_CASE(
	"extent_pivot_descriptor should have no upper bound unless it is given "
	"one",
	"[extent_pivot_descriptor]"
)
{
	const extent_pivot_descriptor descriptor(
		extent_pivot_source::inputs,
		make_extent_domain<positive_extent_domain>()
	);
	CHECK_FALSE( descriptor.has_upper_bound() );
	CHECK( descriptor.get_upper_bound() == no_extent_bound );
}

TEST_CASE(
	"extent_pivot_descriptor should store the variable that bounds it",
	"[extent_pivot_descriptor]"
)
{
	const extent_pivot_descriptor descriptor(
		extent_pivot_source::operation,
		make_extent_domain<positive_extent_domain>(),
		2
	);
	CHECK( descriptor.has_upper_bound() );
	CHECK( descriptor.get_upper_bound() == 2 );
}
