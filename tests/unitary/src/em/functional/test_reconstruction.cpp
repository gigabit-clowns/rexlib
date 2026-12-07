// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/em/functional/reconstruction.hpp>

#include <rexlib/em/ops/reconstruction/correct_gridding_3d_operation.hpp>
#include <rexlib/em/ops/reconstruction/insert_ctf_slices_operation.hpp>
#include <rexlib/em/ops/reconstruction/insert_slices_operation.hpp>
#include <rexlib/em/ops/reconstruction/insert_weighted_slices_operation.hpp>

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
 * @brief Whether @p op is an @p Op carrying a window of the given profile
 * and half-width.
 */
template <typename Op>
bool has_window(
	const operation &op,
	gridding_profile profile,
	double half_width
)
{
	const auto *typed = dynamic_cast<const Op*>(&op);
	return
		typed &&
		typed->get_window().get_profile() == profile &&
		typed->get_window().get_half_width() == half_width;
}

/**
 * @brief Whether @p op is a correct_gridding_3d_operation carrying the
 * given grid extent.
 */
bool has_grid_extent(const operation &op, std::size_t grid_extent)
{
	const auto *typed =
		dynamic_cast<const correct_gridding_3d_operation*>(&op);
	return typed && typed->get_grid_extent() == grid_extent;
}

/**
 * @brief Whether @p op is an insert_ctf_slices_operation carrying the given
 * optics and pixel size.
 */
bool has_ctf_parameters(
	const operation &op,
	double voltage,
	double spherical_aberration,
	double amplitude_contrast,
	double pixel_size
)
{
	const auto *typed = dynamic_cast<const insert_ctf_slices_operation*>(&op);
	return
		typed &&
		typed->get_optics().get_voltage() == voltage &&
		typed->get_optics().get_spherical_aberration() ==
			spherical_aberration &&
		typed->get_optics().get_amplitude_contrast() == amplitude_contrast &&
		typed->get_pixel_size() == pixel_size;
}

} // anonymous namespace

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"insert_slices dispatches an insert_slices_operation carrying the window "
	"over the accumulators and the slices, with the shifts and the weights "
	"after the transforms",
	"[em_reconstruction]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 7> storages;
	const array numerator = make_operand(
		storages[0],
		numerical_type::complex_float32
	);
	const array denominator = make_operand(storages[1]);
	const array slices = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[3]);
	const array shifts = make_operand(storages[4]);
	const array weights = make_operand(storages[5]);
	const array radial_weights = make_operand(storages[6]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<insert_slices_operation>(_1) )
		.WITH(
			has_window<insert_slices_operation>(
				_1,
				gridding_profile::triangle,
				1.0
			)
		)
		.WITH( _2.size() == 2 )
		.WITH( _3.size() == 7 )
		.LR_WITH( in_session(_4) )
		.WITH( storage_of(_2, 0) == nullptr )
		.WITH( storage_of(_2, 1) == nullptr )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 1) == storages[1].get() )
		.LR_WITH( storage_of(_3, 2) == storages[2].get() )
		.LR_WITH( storage_of(_3, 3) == storages[3].get() )
		.LR_WITH( storage_of(_3, 4) == storages[4].get() )
		.LR_WITH( storage_of(_3, 5) == storages[5].get() )
		.LR_WITH( storage_of(_3, 6) == storages[6].get() );

	insert_slices(
		numerator,
		denominator,
		slices,
		transforms,
		shifts,
		weights,
		radial_weights,
		gridding_window::linear(),
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"insert_slices writes into the outputs it is given",
	"[em_reconstruction]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 7> storages;
	array numerator = make_operand(
		storages[0],
		numerical_type::complex_float32
	);
	array denominator = make_operand(storages[1]);
	const array slices = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[3]);
	const array shifts = make_operand(storages[4]);
	const array weights = make_operand(storages[5]);
	const array radial_weights = make_operand(storages[6]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<insert_slices_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == storages[0].get() )
		.LR_WITH( storage_of(_2, 1) == storages[1].get() )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 1) == storages[1].get() );

	const auto result = insert_slices(
		numerator,
		denominator,
		slices,
		transforms,
		shifts,
		weights,
		radial_weights,
		gridding_window::nearest(),
		context,
		&numerator,
		&denominator
	);

	CHECK( result.first.get_storage() == storages[0].get() );
	CHECK( result.second.get_storage() == storages[1].get() );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"insert_weighted_slices dispatches an insert_weighted_slices_operation "
	"with the spectrum weights after the slices, and the shifts and the "
	"weights after the transforms",
	"[em_reconstruction]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 8> storages;
	const array numerator = make_operand(
		storages[0],
		numerical_type::complex_float32
	);
	const array denominator = make_operand(storages[1]);
	const array slices = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array spectrum_weights = make_operand(storages[3]);
	const array transforms = make_operand(storages[4]);
	const array shifts = make_operand(storages[5]);
	const array weights = make_operand(storages[6]);
	const array radial_weights = make_operand(storages[7]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<insert_weighted_slices_operation>(_1) )
		.WITH(
			has_window<insert_weighted_slices_operation>(
				_1,
				gridding_profile::box,
				0.5
			)
		)
		.WITH( _2.size() == 2 )
		.WITH( _3.size() == 8 )
		.LR_WITH( in_session(_4) )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 1) == storages[1].get() )
		.LR_WITH( storage_of(_3, 2) == storages[2].get() )
		.LR_WITH( storage_of(_3, 3) == storages[3].get() )
		.LR_WITH( storage_of(_3, 4) == storages[4].get() )
		.LR_WITH( storage_of(_3, 5) == storages[5].get() )
		.LR_WITH( storage_of(_3, 6) == storages[6].get() )
		.LR_WITH( storage_of(_3, 7) == storages[7].get() );

	insert_weighted_slices(
		numerator,
		denominator,
		slices,
		spectrum_weights,
		transforms,
		shifts,
		weights,
		radial_weights,
		gridding_window::nearest(),
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"insert_ctf_slices dispatches an insert_ctf_slices_operation carrying "
	"the optics and the pixel size, with the CTF after the shifts and the "
	"weights after the CTF",
	"[em_reconstruction]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 8> storages;
	const array numerator = make_operand(
		storages[0],
		numerical_type::complex_float32
	);
	const array denominator = make_operand(storages[1]);
	const array slices = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[3]);
	const array shifts = make_operand(storages[4]);
	const array ctf = make_operand(storages[5]);
	const array weights = make_operand(storages[6]);
	const array radial_weights = make_operand(storages[7]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<insert_ctf_slices_operation>(_1) )
		.WITH(
			has_window<insert_ctf_slices_operation>(
				_1,
				gridding_profile::kaiser_bessel,
				2.0
			)
		)
		.WITH( has_ctf_parameters(_1, 300, 2.7, 0.1, 1.5) )
		.WITH( _2.size() == 2 )
		.WITH( _3.size() == 8 )
		.LR_WITH( in_session(_4) )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 1) == storages[1].get() )
		.LR_WITH( storage_of(_3, 2) == storages[2].get() )
		.LR_WITH( storage_of(_3, 3) == storages[3].get() )
		.LR_WITH( storage_of(_3, 4) == storages[4].get() )
		.LR_WITH( storage_of(_3, 5) == storages[5].get() )
		.LR_WITH( storage_of(_3, 6) == storages[6].get() )
		.LR_WITH( storage_of(_3, 7) == storages[7].get() );

	insert_ctf_slices(
		numerator,
		denominator,
		slices,
		transforms,
		shifts,
		ctf,
		weights,
		radial_weights,
		gridding_window::kaiser_bessel(2.0, 10.0),
		ctf_optics(300, 2.7, 0.1),
		1.5,
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"insert_ctf_slices rejects a pixel size that is not positive",
	"[em_reconstruction]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 8> storages;
	const array numerator = make_operand(
		storages[0],
		numerical_type::complex_float32
	);
	const array denominator = make_operand(storages[1]);
	const array slices = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[3]);
	const array shifts = make_operand(storages[4]);
	const array ctf = make_operand(storages[5]);
	const array weights = make_operand(storages[6]);
	const array radial_weights = make_operand(storages[7]);

	CHECK_THROWS_AS(
		insert_ctf_slices(
			numerator,
			denominator,
			slices,
			transforms,
			shifts,
			ctf,
			weights,
			radial_weights,
			gridding_window::linear(),
			ctf_optics(300, 2.7, 0.1),
			0.0,
			context
		),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"correct_gridding_3d dispatches a correct_gridding_3d_operation carrying "
	"the window and the grid extent",
	"[em_reconstruction]"
)
{
	std::shared_ptr<mock_buffer> storage;
	const array volume = make_operand(storage);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<correct_gridding_3d_operation>(_1) )
		.WITH(
			has_window<correct_gridding_3d_operation>(
				_1, gridding_profile::kaiser_bessel, 2.0
			)
		)
		.WITH( has_grid_extent(_1, 128) )
		.WITH( _2.size() == 1 )
		.WITH( _3.size() == 1 )
		.LR_WITH( in_session(_4) )
		.WITH( storage_of(_2, 0) == nullptr )
		.LR_WITH( storage_of(_3, 0) == storage.get() );

	correct_gridding_3d(
		volume,
		gridding_window::kaiser_bessel(2.0, 9.0),
		128,
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"correct_gridding_3d passes the output it is given",
	"[em_reconstruction]"
)
{
	std::shared_ptr<mock_buffer> storage;
	std::shared_ptr<mock_buffer> out_storage;
	const array volume = make_operand(storage);
	array out = make_operand(out_storage);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<correct_gridding_3d_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == out_storage.get() )
		.LR_WITH( storage_of(_3, 0) == storage.get() );

	correct_gridding_3d(
		volume,
		gridding_window::linear(),
		64,
		context,
		&out
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"correct_gridding_3d rejects a grid extent of 0",
	"[em_reconstruction]"
)
{
	std::shared_ptr<mock_buffer> storage;
	const array volume = make_operand(storage);

	CHECK_THROWS_AS(
		correct_gridding_3d(volume, gridding_window::linear(), 0, context),
		std::invalid_argument
	);
}
