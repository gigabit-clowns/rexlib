// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <core/ndarray/array_implementation.hpp>

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>

#include "../hardware/mock/mock_buffer.hpp"
#include "describe_contents.hpp"

#include <rexlib/core/ndarray/const_array_ref.hpp>

#include <cstddef>
#include <memory>
#include <vector>

using namespace rexlib;

namespace
{

array_descriptor make_descriptor(
	const std::vector<std::size_t> &extents,
	numerical_type data_type
)
{
	return array_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		data_type
	);
}

} // anonymous namespace

TEST_CASE(
	"Default constructed array_implementation should hold nothing",
	"[array_implementation]"
)
{
	const array_implementation implementation;

	CHECK( implementation.get_storage() == nullptr );
	CHECK( implementation.share_storage() == nullptr );
	CHECK( implementation.get_access_hazard_tracker() == nullptr );
	CHECK( implementation.get_content_stamp_source() == nullptr );
	CHECK( implementation.get_descriptor() == array_descriptor() );
}

TEST_CASE(
	"Constructing an array_implementation should store its attributes",
	"[array_implementation]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	const auto descriptor = make_descriptor({20, 50}, numerical_type::int32);

	const array_implementation implementation(storage, descriptor);

	CHECK( implementation.get_storage() == storage.get() );
	CHECK( implementation.share_storage() == storage );
	CHECK( implementation.get_descriptor() == descriptor );
}

TEST_CASE(
	"Constructing an array_implementation should give it a tracker of its "
	"own",
	"[array_implementation]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	const auto descriptor = make_descriptor({20, 50}, numerical_type::int32);

	const array_implementation first(storage, descriptor);
	const array_implementation second(storage, descriptor);

	REQUIRE( first.get_access_hazard_tracker() != nullptr );
	REQUIRE( second.get_access_hazard_tracker() != nullptr );
	CHECK(
		first.get_access_hazard_tracker() !=
		second.get_access_hazard_tracker()
	);
}

TEST_CASE(
	"Constructing an array_implementation from another should share its "
	"storage and its tracker under the new descriptor",
	"[array_implementation]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	const array_implementation source(
		storage,
		make_descriptor({20, 50}, numerical_type::int32)
	);
	const auto descriptor = make_descriptor({10, 100}, numerical_type::int32);

	const array_implementation view(source, descriptor);

	CHECK( view.share_storage() == storage );
	CHECK( view.get_descriptor() == descriptor );
	CHECK(
		view.get_access_hazard_tracker() ==
		source.get_access_hazard_tracker()
	);
}

TEST_CASE(
	"Copying an array_implementation should share its tracker",
	"[array_implementation]"
)
{
	const array_implementation source(
		std::make_shared<mock_buffer>(),
		make_descriptor({20, 50}, numerical_type::int32)
	);

	const array_implementation copy(source);

	CHECK( copy.share_storage() == source.share_storage() );
	CHECK( copy.get_descriptor() == source.get_descriptor() );
	CHECK(
		copy.get_access_hazard_tracker() ==
		source.get_access_hazard_tracker()
	);
}

TEST_CASE(
	"Constructing an array_implementation over supplied storage should give "
	"no known contents",
	"[array_implementation]"
)
{
	const array_implementation implementation(
		std::make_shared<mock_buffer>(),
		make_descriptor({20, 50}, numerical_type::int32)
	);
	const const_array_ref subject(&implementation);

	REQUIRE( implementation.get_content_stamp_source() != nullptr );
	CHECK_FALSE(
		describe_contents(subject).has_contents_of(describe_contents(subject))
	);
}

TEST_CASE(
	"make_allocated in array_implementation should store the attributes and "
	"give known contents",
	"[array_implementation]"
)
{
	const auto storage = std::make_shared<mock_buffer>();
	const auto descriptor = make_descriptor({20, 50}, numerical_type::int32);

	const auto implementation =
		array_implementation::make_allocated(storage, descriptor);
	const const_array_ref subject(&implementation);

	CHECK( implementation.get_storage() == storage.get() );
	CHECK( implementation.get_descriptor() == descriptor );
	REQUIRE( implementation.get_access_hazard_tracker() != nullptr );
	REQUIRE( implementation.get_content_stamp_source() != nullptr );
	CHECK(
		describe_contents(subject).has_contents_of(describe_contents(subject))
	);
}

TEST_CASE(
	"make_allocated in array_implementation should give each memory "
	"contents of its own",
	"[array_implementation]"
)
{
	const auto descriptor = make_descriptor({20, 50}, numerical_type::int32);

	const auto first = array_implementation::make_allocated(
		std::make_shared<mock_buffer>(),
		descriptor
	);
	const auto second = array_implementation::make_allocated(
		std::make_shared<mock_buffer>(),
		descriptor
	);

	CHECK(
		first.get_content_stamp_source() != second.get_content_stamp_source()
	);
	CHECK_FALSE(
		describe_contents(const_array_ref(&first)).has_contents_of(
			describe_contents(const_array_ref(&second))
		)
	);
}

TEST_CASE(
	"An array_implementation should share the contents of the one it is "
	"constructed or copied from",
	"[array_implementation]"
)
{
	const auto source = array_implementation::make_allocated(
		std::make_shared<mock_buffer>(),
		make_descriptor({20, 50}, numerical_type::int32)
	);

	const array_implementation view(
		source,
		make_descriptor({10, 100}, numerical_type::int32)
	);
	const array_implementation copy(source);

	CHECK(
		view.get_content_stamp_source() == source.get_content_stamp_source()
	);
	CHECK(
		copy.get_content_stamp_source() == source.get_content_stamp_source()
	);

	// The copy is the same operand. The view is another one over the same
	// memory, and holds something else.
	const auto described = describe_contents(const_array_ref(&source));
	CHECK(
		describe_contents(const_array_ref(&copy)).has_contents_of(described)
	);
	CHECK_FALSE(
		describe_contents(const_array_ref(&view)).has_contents_of(described)
	);
}
