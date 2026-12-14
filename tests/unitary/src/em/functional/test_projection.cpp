// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/em/functional/projection.hpp>

#include <rexlib/em/ops/projection/extract_slices_operation.hpp>

#include "../../functional/fixtures/verb_dispatch_fixture.hpp"

#include <array>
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
 * @brief Whether @p op is an extract_slices_operation carrying the given
 * extent, a window of the given profile and half-width, and a precision.
 */
bool has_parameters(
	const operation &op,
	std::size_t extent,
	gridding_profile profile,
	double half_width,
	weight_precision precision = weight_precision::exact
)
{
	const auto *typed = dynamic_cast<const extract_slices_operation*>(&op);
	return
		typed &&
		typed->get_parameters().get_extent() == extent &&
		typed->get_window().get_profile() == profile &&
		typed->get_window().get_half_width() == half_width &&
		typed->get_weight_precision() == precision;
}

} // anonymous namespace

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"extract_slices dispatches an extract_slices_operation carrying the "
	"extent and the window over the volume, the transforms and the weights",
	"[em_projection]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 3> storages;
	const array volume = make_operand(
		storages[0],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[1]);
	const array radial_weights = make_operand(storages[2]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<extract_slices_operation>(_1) )
		.WITH( has_parameters(_1, 64, gridding_profile::kaiser_bessel, 2.0) )
		.WITH( _2.size() == 1 )
		.WITH( _3.size() == 3 )
		.LR_WITH( in_session(_4) )
		.WITH( storage_of(_2, 0) == nullptr )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 1) == storages[1].get() )
		.LR_WITH( storage_of(_3, 2) == storages[2].get() );

	extract_slices(
		volume,
		transforms,
		radial_weights,
		64,
		gridding_window::kaiser_bessel(2.0, 9.0),
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"extract_slices dispatches the weight precision it is given",
	"[em_projection]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 3> storages;
	const array volume = make_operand(
		storages[0],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[1]);
	const array radial_weights = make_operand(storages[2]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH(
			has_parameters(
				_1,
				32,
				gridding_profile::triangle,
				1.0,
				weight_precision::coarse
			)
		)
		.LR_WITH( in_session(_4) );

	extract_slices(
		volume,
		transforms,
		radial_weights,
		32,
		gridding_window::linear(),
		weight_precision::coarse,
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"extract_slices passes the output it is given",
	"[em_projection]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 3> storages;
	std::shared_ptr<mock_buffer> out_storage;
	const array volume = make_operand(
		storages[0],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[1]);
	const array radial_weights = make_operand(storages[2]);
	array out = make_operand(out_storage, numerical_type::complex_float32);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<extract_slices_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == out_storage.get() )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() );

	const auto result = extract_slices(
		volume,
		transforms,
		radial_weights,
		64,
		gridding_window::linear(),
		context,
		&out
	);

	CHECK( result.get_storage() == out_storage.get() );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"extract_slices rejects an extent of 0",
	"[em_projection]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 3> storages;
	const array volume = make_operand(
		storages[0],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[1]);
	const array radial_weights = make_operand(storages[2]);

	CHECK_THROWS_AS(
		extract_slices(
			volume,
			transforms,
			radial_weights,
			0,
			gridding_window::linear(),
			context
		),
		std::invalid_argument
	);
}
