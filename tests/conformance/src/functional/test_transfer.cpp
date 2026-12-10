// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_template_test_macros.hpp>

#include <rexlib/functional/transfer.hpp>

#include "../fixtures/conformance_fixture.hpp"
#include "../fixtures/verb_type_sweep.hpp"

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>

#include <complex>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace rexlib;

namespace
{

// TEMPLATE_LIST_TEST_CASE_METHOD requires the fixture to be a class template.
template <typename T>
class conformance_fixture_tmpl : public conformance_fixture
{
};

using all_types = type_list_cat_t<
	type_list<bool>,
	type_list<char>,
	type_list<std::int8_t, std::int16_t, std::int32_t, std::int64_t>,
	type_list<std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t>,
	type_list<float16_t, float32_t, float64_t>,
	type_list<
		std::complex<float16_t>,
		std::complex<float32_t>,
		std::complex<float64_t>
	>
>;

// Values that differ from their neighbours, so that a copy that moves or
// repeats an element is seen.
template <typename T>
std::vector<T> make_values(std::size_t count)
{
	std::vector<T> result;
	result.reserve(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		result.push_back(
			test::element_value(static_cast<double>(i + 1)).as<T>()
		);
	}
	return result;
}

template <>
std::vector<bool> make_values<bool>(std::size_t count)
{
	std::vector<bool> result;
	result.reserve(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		result.push_back(i % 2 == 0);
	}
	return result;
}

} // anonymous namespace


TEST_CASE_METHOD(
	conformance_fixture,
	"transfer to host aliases an array already in host memory",
	"[array_transfer]"
)
{
	const auto descriptor = make_descriptor({ 2, 3 });
	const auto values = make_values<float>(6);
	auto source = make_host_array(descriptor, values);

	const auto result = transfer(
		source,
		memory_resource_affinity::host,
		context
	);

	CHECK( result.get_descriptor() == descriptor );
	CHECK( result.get_storage() == source.get_storage() );
	CHECK( download<float>(result) == values );
}

TEMPLATE_LIST_TEST_CASE_METHOD(
	conformance_fixture_tmpl,
	"transfer_copy duplicates the source into independent storage",
	"[array_transfer]",
	all_types
)
{
	const auto descriptor =
		this->make_descriptor({ 2, 3 }, numerical_type_of<TestType>::value);
	const auto values = make_values<TestType>(6);
	const auto source = this->make_host_array(descriptor, values);

	const auto result = transfer_copy(
		source,
		memory_resource_affinity::device,
		this->context
	);

	CHECK( result.get_descriptor() == descriptor );
	CHECK( result.get_storage() != source.get_storage() );
	CHECK( this->template download<TestType>(result) == values );
}

TEST_CASE_METHOD(
	conformance_fixture,
	"transfer_copy writes into the storage of the output array it is given",
	"[array_transfer]"
)
{
	const auto descriptor = make_descriptor({ 2, 3 });
	const auto values = make_values<float>(6);
	const auto source = make_host_array(descriptor, values);
	auto out = make_host_array(descriptor, std::vector<float>(6, 0.0F));
	const auto *out_storage = out.get_storage();

	const auto result = transfer_copy(
		source,
		memory_resource_affinity::host,
		context,
		&out
	);

	CHECK( result.get_storage() == out_storage );
	CHECK( result.get_storage() != source.get_storage() );
	CHECK( download<float>(result) == values );
}

TEMPLATE_LIST_TEST_CASE_METHOD(
	conformance_fixture_tmpl,
	"to_device_copy and to_host_copy duplicate into independent storage",
	"[array_transfer]",
	all_types
)
{
	const auto descriptor =
		this->make_descriptor({ 2, 3 }, numerical_type_of<TestType>::value);
	const auto values = make_values<TestType>(6);
	const auto source = this->make_host_array(descriptor, values);

	const auto on_device = to_device_copy(source, this->context);
	CHECK( on_device.get_storage() != source.get_storage() );

	const auto on_host = to_host_copy(on_device, this->context);
	CHECK( on_host.get_storage() != source.get_storage() );
	CHECK( on_host.get_storage() != on_device.get_storage() );

	CHECK( this->template download<TestType>(on_device) == values );
	CHECK( this->template download<TestType>(on_host) == values );
}
