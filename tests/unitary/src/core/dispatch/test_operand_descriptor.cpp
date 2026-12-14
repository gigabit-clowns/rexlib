// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/memory_resource.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>

#include "../hardware/mock/mock_buffer.hpp"

#include <core/ndarray/array_implementation.hpp>
#include <core/ndarray/content_stamp_source.hpp>

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

using namespace rexlib;

TEST_CASE(
	"Default constructed operand_descriptor should have an empty array "
	"descriptor and a null memory resource",
	"[operand_descriptor]"
)
{
	operand_descriptor operand;
	CHECK( operand.get_array_descriptor() == array_descriptor() );
	CHECK( operand.get_memory_resource() == nullptr );
	CHECK( operand.get_layout() == strided_layout() );
	CHECK( operand.get_data_type() == numerical_type::unknown );
}

TEST_CASE(
	"Constructing an operand_descriptor with an array descriptor and a "
	"memory resource should store its attributes",
	"[operand_descriptor]"
)
{
	const std::vector<std::size_t> extents = {20, 30, 2, 16};
	const auto layout =
		strided_layout::make_contiguous_layout(make_span(extents));
	const auto data_type = numerical_type::float32;
	const array_descriptor descriptor(layout, data_type);
	const auto* resource = &get_host_memory_resource();

	operand_descriptor operand(descriptor, resource);
	CHECK( operand.get_array_descriptor() == descriptor );
	CHECK( operand.get_memory_resource() == resource );
}

TEST_CASE(
	"Constructing an operand_descriptor with layout and data type should "
	"store its attributes",
	"[operand_descriptor]"
)
{
	const std::vector<std::size_t> extents = {20, 30, 2, 16};
	const auto layout =
		strided_layout::make_contiguous_layout(make_span(extents));
	const auto data_type = numerical_type::float32;
	const auto* resource = &get_host_memory_resource();

	operand_descriptor operand(layout, data_type, resource);
	CHECK( operand.get_layout() == layout );
	CHECK( operand.get_data_type() == data_type );
	CHECK( operand.get_memory_resource() == resource );
}

TEST_CASE(
	"Operand descriptors should be equal if the descriptor and memory "
	"resource are equal",
	"[operand_descriptor]"
)
{
	const std::vector<std::size_t> extents = {20, 30, 2, 16};
	const auto layout =
		strided_layout::make_contiguous_layout(make_span(extents));
	const auto data_type = numerical_type::float32;
	const array_descriptor descriptor(layout, data_type);
	const auto* resource = &get_host_memory_resource();

	const operand_descriptor operand1(descriptor, resource);
	const operand_descriptor operand2(descriptor, resource);

	CHECK( operand1 == operand2 );
	CHECK( (operand1 != operand2) == false );
}

TEST_CASE(
	"Operand descriptors should be unequal if descriptor or memory "
	"resource mismatch",
	"[operand_descriptor]"
)
{
	const std::vector<std::size_t> extents1 = {20, 30, 2, 16};
	const std::vector<std::size_t> extents2 = {20, 30, 3, 16};
	const auto layout1 =
		strided_layout::make_contiguous_layout(make_span(extents1));
	const auto layout2 =
		strided_layout::make_contiguous_layout(make_span(extents2));
	const auto data_type = numerical_type::float32;
	const auto* resource = &get_host_memory_resource();

	const operand_descriptor operand1(layout1, data_type, resource);
	const operand_descriptor operand2(layout2, data_type, resource);
	const operand_descriptor operand3(layout1, data_type, nullptr);

	CHECK( operand1 != operand2 );
	CHECK( operand1 != operand3 );
	CHECK( operand2 != operand3 );
}

TEST_CASE(
	"hash value of two equal operand descriptors should be equal",
	"[operand_descriptor]"
)
{
	const std::vector<std::size_t> extents = {20, 30, 2, 16};
	const auto layout =
		strided_layout::make_contiguous_layout(make_span(extents));
	const auto data_type = numerical_type::float32;
	const auto* resource = &get_host_memory_resource();

	const operand_descriptor operand1(layout, data_type, resource);
	const operand_descriptor operand2(layout, data_type, resource);

	CHECK( operand1.hash() == operand2.hash() );
}

TEST_CASE(
	"hash value of operand descriptors should be different for different "
	"descriptors or memory resources",
	"[operand_descriptor]"
)
{
	const std::vector<std::size_t> extents = {20, 30, 2, 16};
	const auto layout =
		strided_layout::make_contiguous_layout(make_span(extents));
	const auto data_type = numerical_type::float32;
	const auto* resource = &get_host_memory_resource();

	const operand_descriptor operand1(layout, data_type, resource);
	const operand_descriptor operand2(layout, data_type, nullptr);
	const operand_descriptor operand3(layout, numerical_type::int32, resource);

	CHECK( operand1.hash() != operand2.hash() );
	CHECK( operand1.hash() != operand3.hash() );
}

TEST_CASE(
	"setters in operand_descriptor should update its attributes",
	"[operand_descriptor]"
)
{
	operand_descriptor operand;
	const std::vector<std::size_t> extents = {20, 30, 2, 16};
	const auto layout =
		strided_layout::make_contiguous_layout(make_span(extents));
	const auto data_type = numerical_type::float32;
	const array_descriptor descriptor(layout, data_type);
	const auto* resource = &get_host_memory_resource();

	operand.set_array_descriptor(descriptor);
	operand.set_memory_resource(resource);

	CHECK( operand.get_array_descriptor() == descriptor );
	CHECK( operand.get_memory_resource() == resource );
}

TEST_CASE(
	"from_array in operand_descriptor should correctly construct from an "
	"array and const_array",
	"[operand_descriptor]"
)
{
	const std::vector<std::size_t> extents = {20, 30};
	const auto layout =
		strided_layout::make_contiguous_layout(make_span(extents));
	const auto data_type = numerical_type::float32;
	const array_descriptor descriptor(layout, data_type);
	auto& resource = get_host_memory_resource();

	const auto storage = std::make_shared<mock_buffer>();
	ALLOW_CALL(std::as_const(*storage), get_memory_resource())
		.LR_RETURN(resource);

	array arr(storage, descriptor);
	const auto operand1 = operand_descriptor::from_array(arr);
	CHECK( operand1.get_array_descriptor() == descriptor );
	CHECK( operand1.get_memory_resource() == &resource );

	const const_array view = arr.share_const();
	const auto operand2 = operand_descriptor::from_array(view);
	CHECK( operand2.get_array_descriptor() == descriptor );
	CHECK( operand2.get_memory_resource() == &resource );
}

namespace
{

operand_descriptor make_stamped_operand(
	const std::vector<std::size_t> &extents,
	numerical_type data_type,
	content_stamp stamp
)
{
	operand_descriptor result(
		strided_layout::make_contiguous_layout(make_span(extents)),
		data_type,
		&get_host_memory_resource()
	);
	result.set_content_stamp(stamp);
	return result;
}

} // anonymous namespace

TEST_CASE(
	"has_contents_of in operand_descriptor should be false without a stamp "
	"of known contents",
	"[operand_descriptor]"
)
{
	const content_stamp_source source(true);
	const auto stamped =
		make_stamped_operand({20, 30}, numerical_type::float32, source.get());
	const auto unknown =
		make_stamped_operand({20, 30}, numerical_type::float32, {});
	const operand_descriptor never_stamped(
		stamped.get_array_descriptor(),
		stamped.get_memory_resource()
	);

	CHECK_FALSE( unknown.has_contents_of(unknown) );
	CHECK_FALSE( unknown.has_contents_of(stamped) );
	CHECK_FALSE( stamped.has_contents_of(unknown) );
	CHECK_FALSE( never_stamped.has_contents_of(never_stamped) );
	CHECK_FALSE( stamped.has_contents_of(never_stamped) );
	CHECK_FALSE( operand_descriptor().has_contents_of(operand_descriptor()) );
}

TEST_CASE(
	"has_contents_of in operand_descriptor should be true for the same "
	"operand with the same stamp",
	"[operand_descriptor]"
)
{
	const content_stamp_source source(true);
	const auto first =
		make_stamped_operand({20, 30}, numerical_type::float32, source.get());
	const auto second =
		make_stamped_operand({20, 30}, numerical_type::float32, source.get());

	CHECK( first.has_contents_of(first) );
	CHECK( first.has_contents_of(second) );
	CHECK( second.has_contents_of(first) );
}

TEST_CASE(
	"has_contents_of in operand_descriptor should be false once the "
	"contents are renewed",
	"[operand_descriptor]"
)
{
	content_stamp_source source(true);
	const auto before =
		make_stamped_operand({20, 30}, numerical_type::float32, source.get());

	source.renew();
	const auto after =
		make_stamped_operand({20, 30}, numerical_type::float32, source.get());

	CHECK_FALSE( after.has_contents_of(before) );
	CHECK_FALSE( before.has_contents_of(after) );
}

TEST_CASE(
	"has_contents_of in operand_descriptor should be false for another "
	"operand over the same memory",
	"[operand_descriptor]"
)
{
	const content_stamp_source source(true);
	const auto stamp = source.get();
	const auto operand =
		make_stamped_operand({20, 30}, numerical_type::float32, stamp);

	SECTION( "with another layout" )
	{
		const auto other =
			make_stamped_operand({30, 20}, numerical_type::float32, stamp);
		CHECK_FALSE( other.has_contents_of(operand) );
	}

	SECTION( "with another offset" )
	{
		const std::vector<std::size_t> extents = {20, 30};
		const std::vector<std::ptrdiff_t> strides = {30, 1};
		operand_descriptor other(
			strided_layout::make_custom_layout(
				make_span(extents),
				make_span(strides),
				600
			),
			numerical_type::float32,
			&get_host_memory_resource()
		);
		other.set_content_stamp(stamp);
		CHECK_FALSE( other.has_contents_of(operand) );
	}

	SECTION( "with another data type" )
	{
		const auto other =
			make_stamped_operand({20, 30}, numerical_type::int32, stamp);
		CHECK_FALSE( other.has_contents_of(operand) );
	}

	SECTION( "with another memory resource" )
	{
		auto other = operand;
		other.set_memory_resource(nullptr);
		CHECK_FALSE( other.has_contents_of(operand) );
	}
}

TEST_CASE(
	"Equality and hash of operand_descriptor should ignore the content "
	"stamp",
	"[operand_descriptor]"
)
{
	content_stamp_source source(true);
	const auto first =
		make_stamped_operand({20, 30}, numerical_type::float32, source.get());
	source.renew();
	const auto second =
		make_stamped_operand({20, 30}, numerical_type::float32, source.get());
	const auto unknown =
		make_stamped_operand({20, 30}, numerical_type::float32, {});

	CHECK( first == second );
	CHECK( first == unknown );
	CHECK( first.hash() == second.hash() );
	CHECK( first.hash() == unknown.hash() );
}

TEST_CASE(
	"Copying or moving an operand_descriptor should carry its content stamp",
	"[operand_descriptor]"
)
{
	const content_stamp_source source(true);
	const auto operand =
		make_stamped_operand({20, 30}, numerical_type::float32, source.get());

	auto copied = operand;
	CHECK( copied.has_contents_of(operand) );

	const auto moved = std::move(copied);
	CHECK( moved.has_contents_of(operand) );

	operand_descriptor assigned;
	assigned = operand;
	CHECK( assigned.has_contents_of(operand) );
}

TEST_CASE(
	"from_array in operand_descriptor should give no known contents",
	"[operand_descriptor]"
)
{
	const std::vector<std::size_t> extents = {20, 30};
	auto &resource = get_host_memory_resource();
	const auto storage = std::make_shared<mock_buffer>();
	ALLOW_CALL(std::as_const(*storage), get_memory_resource())
		.LR_RETURN(resource);

	const array source(
		std::make_shared<const array_implementation>(
			array_implementation::make_allocated(
				storage,
				array_descriptor(
					strided_layout::make_contiguous_layout(make_span(extents)),
					numerical_type::float32
				)
			)
		)
	);

	const auto operand = operand_descriptor::from_array(source);
	CHECK_FALSE( operand.has_contents_of(operand) );
}
