// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/em/functional/alignment.hpp>

#include <rexlib/em/ops/alignment/match_ctf_slices_operation.hpp>

#include "../../functional/fixtures/verb_dispatch_fixture.hpp"

#include <array>
#include <memory>
#include <stdexcept>

using namespace rexlib;
using namespace rexlib::em;
using rexlib::test::verb_dispatch_fixture;
using trompeloeil::_;

namespace
{

/**
 * @brief Whether @p op is a match_ctf_slices_operation carrying a window of
 * the given profile and half-width.
 */
bool has_window(
	const operation &op,
	gridding_profile profile,
	double half_width
)
{
	const auto *typed = dynamic_cast<const match_ctf_slices_operation*>(&op);
	return
		typed &&
		typed->get_window().get_profile() == profile &&
		typed->get_window().get_half_width() == half_width;
}

/**
 * @brief Whether @p op is a match_ctf_slices_operation carrying the given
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
	const auto *typed = dynamic_cast<const match_ctf_slices_operation*>(&op);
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
	"match_ctf_slices dispatches a match_ctf_slices_operation carrying the "
	"window, the optics and the pixel size over its seven inputs in order",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 7> storages;
	const array log_prior = make_operand(storages[0]);
	const array images = make_operand(
		storages[1],
		numerical_type::complex_float32
	);
	const array volumes = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[3]);
	const array shifts = make_operand(storages[4]);
	const array ctf = make_operand(storages[5]);
	const array radial_weights = make_operand(storages[6]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<match_ctf_slices_operation>(_1) )
		.WITH( has_window(_1, gridding_profile::kaiser_bessel, 2.0) )
		.WITH( has_ctf_parameters(_1, 300, 2.7, 0.1, 1.5) )
		.WITH( _2.size() == 1 )
		.WITH( _3.size() == 7 )
		.LR_WITH( in_session(_4) )
		.WITH( storage_of(_2, 0) == nullptr )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 1) == storages[1].get() )
		.LR_WITH( storage_of(_3, 2) == storages[2].get() )
		.LR_WITH( storage_of(_3, 3) == storages[3].get() )
		.LR_WITH( storage_of(_3, 4) == storages[4].get() )
		.LR_WITH( storage_of(_3, 5) == storages[5].get() )
		.LR_WITH( storage_of(_3, 6) == storages[6].get() );

	match_ctf_slices(
		log_prior,
		images,
		volumes,
		transforms,
		shifts,
		ctf,
		radial_weights,
		gridding_window::kaiser_bessel(2.0, 10.0),
		ctf_optics(300, 2.7, 0.1),
		1.5,
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"match_ctf_slices passes the prior it is given as the output",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 7> storages;
	array log_prior = make_operand(storages[0]);
	const array images = make_operand(
		storages[1],
		numerical_type::complex_float32
	);
	const array volumes = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[3]);
	const array shifts = make_operand(storages[4]);
	const array ctf = make_operand(storages[5]);
	const array radial_weights = make_operand(storages[6]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<match_ctf_slices_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() );

	const auto result = match_ctf_slices(
		log_prior,
		images,
		volumes,
		transforms,
		shifts,
		ctf,
		radial_weights,
		gridding_window::linear(),
		ctf_optics(300, 2.7, 0.1),
		1.5,
		context,
		&log_prior
	);

	CHECK( result.get_storage() == storages[0].get() );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"match_ctf_slices rejects a pixel size that is not positive",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 7> storages;
	const array log_prior = make_operand(storages[0]);
	const array images = make_operand(
		storages[1],
		numerical_type::complex_float32
	);
	const array volumes = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[3]);
	const array shifts = make_operand(storages[4]);
	const array ctf = make_operand(storages[5]);
	const array radial_weights = make_operand(storages[6]);

	CHECK_THROWS_AS(
		match_ctf_slices(
			log_prior,
			images,
			volumes,
			transforms,
			shifts,
			ctf,
			radial_weights,
			gridding_window::linear(),
			ctf_optics(300, 2.7, 0.1),
			0.0,
			context
		),
		std::invalid_argument
	);
}
