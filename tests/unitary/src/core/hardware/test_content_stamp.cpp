// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/hardware/content_stamp.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>

using namespace rexlib;

TEST_CASE(
	"A default constructed content_stamp should stand for no known contents",
	"[content_stamp]"
)
{
	// A stamp has no comparison of its own: it is compared as the stamp of
	// an operand.
	operand_descriptor operand;
	operand.set_content_stamp(content_stamp());

	operand_descriptor other;
	other.set_content_stamp(content_stamp());

	CHECK_FALSE( operand.has_contents_of(operand) );
	CHECK_FALSE( operand.has_contents_of(other) );
}
