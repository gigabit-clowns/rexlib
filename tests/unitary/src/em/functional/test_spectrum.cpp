// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/em/functional/spectrum.hpp>

#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_2d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_3d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_correlation_2d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_correlation_3d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_count_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_count_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_cross_power_2d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_cross_power_3d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_power_2d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_power_3d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/radial_half_spectrum_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/radial_half_spectrum_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/translate_half_spectrum_2d_operation.hpp> // editorconfig-checker-disable-line

#include "../../functional/fixtures/verb_dispatch_fixture.hpp"

#include <cstddef>
#include <memory>
#include <stdexcept>

using namespace rexlib;
using namespace rexlib::em;
using rexlib::test::verb_dispatch_fixture;
using trompeloeil::_;

namespace
{

/**
 * @brief Whether @p op is an Op carrying the given extent.
 */
template <typename Op>
bool has_extent(const operation &op, std::size_t extent)
{
	const auto *typed = dynamic_cast<const Op*>(&op);
	return typed && typed->get_parameters().get_extent() == extent;
}

} // anonymous namespace

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"half_spectrum_radial_average_2d dispatches a "
	"half_spectrum_radial_average_2d_operation",
	"[em_spectrum]"
)
{
	check_unary_verb<half_spectrum_radial_average_2d_operation>(
		&half_spectrum_radial_average_2d
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"half_spectrum_radial_average_3d dispatches a "
	"half_spectrum_radial_average_3d_operation",
	"[em_spectrum]"
)
{
	check_unary_verb<half_spectrum_radial_average_3d_operation>(
		&half_spectrum_radial_average_3d
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"half_spectrum_radial_count_2d dispatches a "
	"half_spectrum_radial_count_2d_operation into an array of the affinity",
	"[em_spectrum]"
)
{
	const auto buffer = std::make_shared<mock_buffer>();
	const auto descriptor = make_descriptor({ 33 }, numerical_type::float64);
	const auto size = compute_storage_requirement(descriptor);

	ALLOW_CALL(*device_allocator, get_max_alignment())
		.RETURN(std::size_t(256));
	REQUIRE_CALL(
		*device_allocator,
		allocate(size, _, default_queue.get(), _)
	)
		.RETURN(buffer);
	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<half_spectrum_radial_count_2d_operation>(_1) )
		.WITH( has_extent<half_spectrum_radial_count_2d_operation>(_1, 64) )
		.WITH( _2.size() == 1 )
		.WITH( _3.empty() )
		.LR_WITH( in_session(_4) )
		.LR_WITH( storage_of(_2, 0) == buffer.get() );

	const auto result = half_spectrum_radial_count_2d(
		64,
		numerical_type::float64,
		memory_resource_affinity::device,
		context
	);

	CHECK( result.get_descriptor() == descriptor );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"half_spectrum_radial_count_2d passes the output it is given",
	"[em_spectrum]"
)
{
	std::shared_ptr<mock_buffer> storage;
	array out = make_operand(storage);
	const auto descriptor = make_descriptor({ 5 });

	ALLOW_CALL(*storage, get_memory_resource())
		.LR_RETURN(host_resource);
	ALLOW_CALL(*storage, get_size())
		.RETURN(std::size_t(24));
	ALLOW_CALL(*host_allocator, get_memory_resource())
		.LR_RETURN(host_resource);
	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<half_spectrum_radial_count_2d_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == storage.get() );

	half_spectrum_radial_count_2d(
		9,
		numerical_type::float32,
		memory_resource_affinity::host,
		context,
		&out
	);

	CHECK( out.get_storage() == storage.get() );
	CHECK( out.get_descriptor() == descriptor );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"half_spectrum_radial_count_2d rejects an extent of 0",
	"[em_spectrum]"
)
{
	CHECK_THROWS_AS(
		half_spectrum_radial_count_2d(
			0,
			numerical_type::float32,
			memory_resource_affinity::host,
			context
		),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"half_spectrum_radial_count_3d dispatches a "
	"half_spectrum_radial_count_3d_operation into an array of the affinity",
	"[em_spectrum]"
)
{
	const auto buffer = std::make_shared<mock_buffer>();
	const auto descriptor = make_descriptor({ 33 }, numerical_type::float64);
	const auto size = compute_storage_requirement(descriptor);

	ALLOW_CALL(*device_allocator, get_max_alignment())
		.RETURN(std::size_t(256));
	REQUIRE_CALL(
		*device_allocator,
		allocate(size, _, default_queue.get(), _)
	)
		.RETURN(buffer);
	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<half_spectrum_radial_count_3d_operation>(_1) )
		.WITH( has_extent<half_spectrum_radial_count_3d_operation>(_1, 64) )
		.WITH( _2.size() == 1 )
		.WITH( _3.empty() )
		.LR_WITH( in_session(_4) )
		.LR_WITH( storage_of(_2, 0) == buffer.get() );

	const auto result = half_spectrum_radial_count_3d(
		64,
		numerical_type::float64,
		memory_resource_affinity::device,
		context
	);

	CHECK( result.get_descriptor() == descriptor );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"half_spectrum_radial_count_3d passes the output it is given",
	"[em_spectrum]"
)
{
	std::shared_ptr<mock_buffer> storage;
	array out = make_operand(storage);
	const auto descriptor = make_descriptor({ 5 });

	ALLOW_CALL(*storage, get_memory_resource())
		.LR_RETURN(host_resource);
	ALLOW_CALL(*storage, get_size())
		.RETURN(std::size_t(24));
	ALLOW_CALL(*host_allocator, get_memory_resource())
		.LR_RETURN(host_resource);
	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<half_spectrum_radial_count_3d_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == storage.get() );

	half_spectrum_radial_count_3d(
		9,
		numerical_type::float32,
		memory_resource_affinity::host,
		context,
		&out
	);

	CHECK( out.get_storage() == storage.get() );
	CHECK( out.get_descriptor() == descriptor );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"half_spectrum_radial_count_3d rejects an extent of 0",
	"[em_spectrum]"
)
{
	CHECK_THROWS_AS(
		half_spectrum_radial_count_3d(
			0,
			numerical_type::float32,
			memory_resource_affinity::host,
			context
		),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"half_spectrum_radial_power_2d dispatches a "
	"half_spectrum_radial_power_2d_operation",
	"[em_spectrum]"
)
{
	check_unary_verb<half_spectrum_radial_power_2d_operation>(
		&half_spectrum_radial_power_2d
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"half_spectrum_radial_power_3d dispatches a "
	"half_spectrum_radial_power_3d_operation",
	"[em_spectrum]"
)
{
	check_unary_verb<half_spectrum_radial_power_3d_operation>(
		&half_spectrum_radial_power_3d
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"half_spectrum_radial_cross_power_2d dispatches a "
	"half_spectrum_radial_cross_power_2d_operation",
	"[em_spectrum]"
)
{
	check_binary_verb<half_spectrum_radial_cross_power_2d_operation>(
		&half_spectrum_radial_cross_power_2d
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"half_spectrum_radial_cross_power_3d dispatches a "
	"half_spectrum_radial_cross_power_3d_operation",
	"[em_spectrum]"
)
{
	check_binary_verb<half_spectrum_radial_cross_power_3d_operation>(
		&half_spectrum_radial_cross_power_3d
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"half_spectrum_radial_correlation_2d dispatches a "
	"half_spectrum_radial_correlation_2d_operation",
	"[em_spectrum]"
)
{
	check_binary_verb<half_spectrum_radial_correlation_2d_operation>(
		&half_spectrum_radial_correlation_2d
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"half_spectrum_radial_correlation_3d dispatches a "
	"half_spectrum_radial_correlation_3d_operation",
	"[em_spectrum]"
)
{
	check_binary_verb<half_spectrum_radial_correlation_3d_operation>(
		&half_spectrum_radial_correlation_3d
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"radial_half_spectrum_2d dispatches a radial_half_spectrum_2d_operation "
	"carrying the extent",
	"[em_spectrum]"
)
{
	std::shared_ptr<mock_buffer> storage;
	const array profile = make_operand(storage);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<radial_half_spectrum_2d_operation>(_1) )
		.WITH( has_extent<radial_half_spectrum_2d_operation>(_1, 64) )
		.WITH( _2.size() == 1 )
		.WITH( _3.size() == 1 )
		.LR_WITH( in_session(_4) )
		.WITH( storage_of(_2, 0) == nullptr )
		.LR_WITH( storage_of(_3, 0) == storage.get() );

	radial_half_spectrum_2d(profile, 64, context);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"radial_half_spectrum_2d passes the output it is given",
	"[em_spectrum]"
)
{
	std::shared_ptr<mock_buffer> storage;
	std::shared_ptr<mock_buffer> out_storage;
	const array profile = make_operand(storage);
	array out = make_operand(out_storage);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<radial_half_spectrum_2d_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == out_storage.get() )
		.LR_WITH( storage_of(_3, 0) == storage.get() );

	radial_half_spectrum_2d(profile, 64, context, &out);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"radial_half_spectrum_2d rejects an extent of 0",
	"[em_spectrum]"
)
{
	std::shared_ptr<mock_buffer> storage;
	const array profile = make_operand(storage);

	CHECK_THROWS_AS(
		radial_half_spectrum_2d(profile, 0, context),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"radial_half_spectrum_3d dispatches a radial_half_spectrum_3d_operation "
	"carrying the extent",
	"[em_spectrum]"
)
{
	std::shared_ptr<mock_buffer> storage;
	const array profile = make_operand(storage);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<radial_half_spectrum_3d_operation>(_1) )
		.WITH( has_extent<radial_half_spectrum_3d_operation>(_1, 64) )
		.WITH( _2.size() == 1 )
		.WITH( _3.size() == 1 )
		.LR_WITH( in_session(_4) )
		.WITH( storage_of(_2, 0) == nullptr )
		.LR_WITH( storage_of(_3, 0) == storage.get() );

	radial_half_spectrum_3d(profile, 64, context);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"radial_half_spectrum_3d passes the output it is given",
	"[em_spectrum]"
)
{
	std::shared_ptr<mock_buffer> storage;
	std::shared_ptr<mock_buffer> out_storage;
	const array profile = make_operand(storage);
	array out = make_operand(out_storage);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<radial_half_spectrum_3d_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == out_storage.get() )
		.LR_WITH( storage_of(_3, 0) == storage.get() );

	radial_half_spectrum_3d(profile, 64, context, &out);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"radial_half_spectrum_3d rejects an extent of 0",
	"[em_spectrum]"
)
{
	std::shared_ptr<mock_buffer> storage;
	const array profile = make_operand(storage);

	CHECK_THROWS_AS(
		radial_half_spectrum_3d(profile, 0, context),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"resize_half_spectrum_2d dispatches a resize_half_spectrum_2d_operation "
	"carrying the extent",
	"[em_spectrum]"
)
{
	std::shared_ptr<mock_buffer> storage;
	const array spectrum = make_operand(storage);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<resize_half_spectrum_2d_operation>(_1) )
		.WITH( has_extent<resize_half_spectrum_2d_operation>(_1, 64) )
		.WITH( _2.size() == 1 )
		.WITH( _3.size() == 1 )
		.LR_WITH( in_session(_4) )
		.WITH( storage_of(_2, 0) == nullptr )
		.LR_WITH( storage_of(_3, 0) == storage.get() );

	resize_half_spectrum_2d(spectrum, 64, context);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"resize_half_spectrum_2d passes the output it is given",
	"[em_spectrum]"
)
{
	std::shared_ptr<mock_buffer> storage;
	std::shared_ptr<mock_buffer> out_storage;
	const array spectrum = make_operand(storage);
	array out = make_operand(out_storage);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<resize_half_spectrum_2d_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == out_storage.get() )
		.LR_WITH( storage_of(_3, 0) == storage.get() );

	resize_half_spectrum_2d(spectrum, 64, context, &out);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"resize_half_spectrum_2d rejects an extent of 0",
	"[em_spectrum]"
)
{
	std::shared_ptr<mock_buffer> storage;
	const array spectrum = make_operand(storage);

	CHECK_THROWS_AS(
		resize_half_spectrum_2d(spectrum, 0, context),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"resize_half_spectrum_3d dispatches a resize_half_spectrum_3d_operation "
	"carrying the extent",
	"[em_spectrum]"
)
{
	std::shared_ptr<mock_buffer> storage;
	const array spectrum = make_operand(storage);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<resize_half_spectrum_3d_operation>(_1) )
		.WITH( has_extent<resize_half_spectrum_3d_operation>(_1, 64) )
		.WITH( _2.size() == 1 )
		.WITH( _3.size() == 1 )
		.LR_WITH( in_session(_4) )
		.WITH( storage_of(_2, 0) == nullptr )
		.LR_WITH( storage_of(_3, 0) == storage.get() );

	resize_half_spectrum_3d(spectrum, 64, context);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"resize_half_spectrum_3d passes the output it is given",
	"[em_spectrum]"
)
{
	std::shared_ptr<mock_buffer> storage;
	std::shared_ptr<mock_buffer> out_storage;
	const array spectrum = make_operand(storage);
	array out = make_operand(out_storage);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<resize_half_spectrum_3d_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == out_storage.get() )
		.LR_WITH( storage_of(_3, 0) == storage.get() );

	resize_half_spectrum_3d(spectrum, 64, context, &out);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"resize_half_spectrum_3d rejects an extent of 0",
	"[em_spectrum]"
)
{
	std::shared_ptr<mock_buffer> storage;
	const array spectrum = make_operand(storage);

	CHECK_THROWS_AS(
		resize_half_spectrum_3d(spectrum, 0, context),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"translate_half_spectrum_2d dispatches a "
	"translate_half_spectrum_2d_operation",
	"[em_spectrum]"
)
{
	check_binary_verb<translate_half_spectrum_2d_operation>(
		&translate_half_spectrum_2d
	);
}
