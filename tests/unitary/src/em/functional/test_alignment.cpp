// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/em/functional/alignment.hpp>

#include <rexlib/em/ops/alignment/correlate_ctf_slices_operation.hpp>
#include <rexlib/em/ops/alignment/correlate_slices_operation.hpp>
#include <rexlib/em/ops/alignment/correlate_weighted_slices_operation.hpp>
#include <rexlib/em/ops/alignment/match_ctf_slices_likelihood_operation.hpp>
#include <rexlib/em/ops/alignment/match_slices_likelihood_operation.hpp>
#include <rexlib/em/ops/alignment/match_weighted_slices_likelihood_operation.hpp> // editorconfig-checker-disable-line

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
 * @brief Whether @p op is an operation of type Op carrying a window of the
 * given profile and half-width.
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
 * @brief Whether @p op is an operation of type Op carrying the given
 * precision.
 */
template <typename Op>
bool has_precision(const operation &op, weight_precision precision)
{
	const auto *typed = dynamic_cast<const Op*>(&op);
	return typed && typed->get_weight_precision() == precision;
}

/**
 * @brief Whether @p op is an operation of type Op carrying the given optics
 * and pixel size.
 */
template <typename Op>
bool has_ctf_parameters(
	const operation &op,
	double voltage,
	double spherical_aberration,
	double amplitude_contrast,
	double pixel_size
)
{
	const auto *typed = dynamic_cast<const Op*>(&op);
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
	"match_ctf_slices_likelihood dispatches a "
	"match_ctf_slices_likelihood_operation carrying the window, the optics and "
	"the pixel size over its seven inputs in order",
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
		.WITH( is_operation<match_ctf_slices_likelihood_operation>(_1) )
		.WITH(
			has_window<match_ctf_slices_likelihood_operation>(
				_1,
				gridding_profile::kaiser_bessel,
				2.0
			)
		)
		.WITH(
			has_ctf_parameters<match_ctf_slices_likelihood_operation>(
				_1,
				300,
				2.7,
				0.1,
				1.5
			)
		)
		.WITH(
			has_precision<match_ctf_slices_likelihood_operation>(
				_1,
				weight_precision::exact
			)
		)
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

	match_ctf_slices_likelihood(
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
	"match_ctf_slices_likelihood dispatches the weight precision it is given",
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
		.WITH(
			has_precision<match_ctf_slices_likelihood_operation>(
				_1,
				weight_precision::coarse
			)
		)
		.WITH(
			has_window<match_ctf_slices_likelihood_operation>(
				_1,
				gridding_profile::triangle,
				1.0
			)
		)
		.WITH(
			has_ctf_parameters<match_ctf_slices_likelihood_operation>(
				_1,
				300,
				2.7,
				0.1,
				1.5
			)
		)
		.LR_WITH( in_session(_4) );

	match_ctf_slices_likelihood(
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
		weight_precision::coarse,
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"match_ctf_slices_likelihood passes the prior it is given as the output",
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
		.WITH( is_operation<match_ctf_slices_likelihood_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() );

	const auto result = match_ctf_slices_likelihood(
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
	"match_ctf_slices_likelihood rejects a pixel size that is not positive",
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
		match_ctf_slices_likelihood(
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

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"correlate_ctf_slices dispatches a correlate_ctf_slices_operation "
	"carrying the window, the optics and the pixel size over its nine "
	"inputs in order",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 9> storages;
	const array cross = make_operand(storages[0]);
	const array power = make_operand(storages[1]);
	const array images = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array volumes = make_operand(
		storages[3],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[4]);
	const array shifts = make_operand(storages[5]);
	const array ctf = make_operand(storages[6]);
	const array weights = make_operand(storages[7]);
	const array radial_weights = make_operand(storages[8]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<correlate_ctf_slices_operation>(_1) )
		.WITH(
			has_window<correlate_ctf_slices_operation>(
				_1,
				gridding_profile::kaiser_bessel,
				2.0
			)
		)
		.WITH(
			has_ctf_parameters<correlate_ctf_slices_operation>(
				_1,
				300,
				2.7,
				0.1,
				1.5
			)
		)
		.WITH(
			has_precision<correlate_ctf_slices_operation>(
				_1,
				weight_precision::exact
			)
		)
		.WITH( _2.size() == 2 )
		.WITH( _3.size() == 9 )
		.LR_WITH( in_session(_4) )
		.WITH( storage_of(_2, 0) == nullptr )
		.WITH( storage_of(_2, 1) == nullptr )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 1) == storages[1].get() )
		.LR_WITH( storage_of(_3, 2) == storages[2].get() )
		.LR_WITH( storage_of(_3, 3) == storages[3].get() )
		.LR_WITH( storage_of(_3, 4) == storages[4].get() )
		.LR_WITH( storage_of(_3, 5) == storages[5].get() )
		.LR_WITH( storage_of(_3, 6) == storages[6].get() )
		.LR_WITH( storage_of(_3, 7) == storages[7].get() )
		.LR_WITH( storage_of(_3, 8) == storages[8].get() );

	correlate_ctf_slices(
		cross,
		power,
		images,
		volumes,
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
	"correlate_ctf_slices dispatches the weight precision it is given",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 9> storages;
	const array cross = make_operand(storages[0]);
	const array power = make_operand(storages[1]);
	const array images = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array volumes = make_operand(
		storages[3],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[4]);
	const array shifts = make_operand(storages[5]);
	const array ctf = make_operand(storages[6]);
	const array weights = make_operand(storages[7]);
	const array radial_weights = make_operand(storages[8]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH(
			has_precision<correlate_ctf_slices_operation>(
				_1,
				weight_precision::coarse
			)
		)
		.WITH(
			has_window<correlate_ctf_slices_operation>(
				_1,
				gridding_profile::triangle,
				1.0
			)
		)
		.WITH(
			has_ctf_parameters<correlate_ctf_slices_operation>(
				_1,
				300,
				2.7,
				0.1,
				1.5
			)
		)
		.LR_WITH( in_session(_4) );

	correlate_ctf_slices(
		cross,
		power,
		images,
		volumes,
		transforms,
		shifts,
		ctf,
		weights,
		radial_weights,
		gridding_window::linear(),
		ctf_optics(300, 2.7, 0.1),
		1.5,
		weight_precision::coarse,
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"correlate_ctf_slices writes into the outputs it is given",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 9> storages;
	array cross = make_operand(storages[0]);
	array power = make_operand(storages[1]);
	const array images = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array volumes = make_operand(
		storages[3],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[4]);
	const array shifts = make_operand(storages[5]);
	const array ctf = make_operand(storages[6]);
	const array weights = make_operand(storages[7]);
	const array radial_weights = make_operand(storages[8]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<correlate_ctf_slices_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == storages[0].get() )
		.LR_WITH( storage_of(_2, 1) == storages[1].get() )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 1) == storages[1].get() );

	const auto result = correlate_ctf_slices(
		cross,
		power,
		images,
		volumes,
		transforms,
		shifts,
		ctf,
		weights,
		radial_weights,
		gridding_window::linear(),
		ctf_optics(300, 2.7, 0.1),
		1.5,
		context,
		&cross,
		&power
	);

	CHECK( result.first.get_storage() == storages[0].get() );
	CHECK( result.second.get_storage() == storages[1].get() );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"correlate_ctf_slices rejects a pixel size that is not positive",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 9> storages;
	const array cross = make_operand(storages[0]);
	const array power = make_operand(storages[1]);
	const array images = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array volumes = make_operand(
		storages[3],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[4]);
	const array shifts = make_operand(storages[5]);
	const array ctf = make_operand(storages[6]);
	const array weights = make_operand(storages[7]);
	const array radial_weights = make_operand(storages[8]);

	CHECK_THROWS_AS(
		correlate_ctf_slices(
			cross,
			power,
			images,
			volumes,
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
	"match_slices_likelihood dispatches a match_slices_likelihood_operation "
	"carrying the window over its six inputs in order",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 6> storages;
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
	const array radial_weights = make_operand(storages[5]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<match_slices_likelihood_operation>(_1) )
		.WITH(
			has_window<match_slices_likelihood_operation>(
				_1,
				gridding_profile::kaiser_bessel,
				2.0
			)
		)
		.WITH(
			has_precision<match_slices_likelihood_operation>(
				_1,
				weight_precision::exact
			)
		)
		.WITH( _2.size() == 1 )
		.WITH( _3.size() == 6 )
		.LR_WITH( in_session(_4) )
		.WITH( storage_of(_2, 0) == nullptr )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 1) == storages[1].get() )
		.LR_WITH( storage_of(_3, 2) == storages[2].get() )
		.LR_WITH( storage_of(_3, 3) == storages[3].get() )
		.LR_WITH( storage_of(_3, 4) == storages[4].get() )
		.LR_WITH( storage_of(_3, 5) == storages[5].get() );

	match_slices_likelihood(
		log_prior,
		images,
		volumes,
		transforms,
		shifts,
		radial_weights,
		gridding_window::kaiser_bessel(2.0, 10.0),
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"match_slices_likelihood dispatches the weight precision it is given",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 6> storages;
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
	const array radial_weights = make_operand(storages[5]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH(
			has_precision<match_slices_likelihood_operation>(
				_1,
				weight_precision::coarse
			)
		)
		.WITH(
			has_window<match_slices_likelihood_operation>(
				_1,
				gridding_profile::triangle,
				1.0
			)
		)
		.LR_WITH( in_session(_4) );

	match_slices_likelihood(
		log_prior,
		images,
		volumes,
		transforms,
		shifts,
		radial_weights,
		gridding_window::linear(),
		weight_precision::coarse,
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"match_slices_likelihood writes into the output it is given",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 6> storages;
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
	const array radial_weights = make_operand(storages[5]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<match_slices_likelihood_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() );

	const auto result = match_slices_likelihood(
		log_prior,
		images,
		volumes,
		transforms,
		shifts,
		radial_weights,
		gridding_window::linear(),
		context,
		&log_prior
	);

	CHECK( result.get_storage() == storages[0].get() );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"match_weighted_slices_likelihood dispatches a "
	"match_weighted_slices_likelihood_operation carrying the window over its "
	"seven inputs in order",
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
	const array spectrum_weights = make_operand(storages[5]);
	const array radial_weights = make_operand(storages[6]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<match_weighted_slices_likelihood_operation>(_1) )
		.WITH(
			has_window<match_weighted_slices_likelihood_operation>(
				_1,
				gridding_profile::kaiser_bessel,
				2.0
			)
		)
		.WITH(
			has_precision<match_weighted_slices_likelihood_operation>(
				_1,
				weight_precision::exact
			)
		)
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

	match_weighted_slices_likelihood(
		log_prior,
		images,
		volumes,
		transforms,
		shifts,
		spectrum_weights,
		radial_weights,
		gridding_window::kaiser_bessel(2.0, 10.0),
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"match_weighted_slices_likelihood dispatches the weight precision it is "
	"given",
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
	const array spectrum_weights = make_operand(storages[5]);
	const array radial_weights = make_operand(storages[6]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH(
			has_precision<match_weighted_slices_likelihood_operation>(
				_1,
				weight_precision::coarse
			)
		)
		.WITH(
			has_window<match_weighted_slices_likelihood_operation>(
				_1,
				gridding_profile::triangle,
				1.0
			)
		)
		.LR_WITH( in_session(_4) );

	match_weighted_slices_likelihood(
		log_prior,
		images,
		volumes,
		transforms,
		shifts,
		spectrum_weights,
		radial_weights,
		gridding_window::linear(),
		weight_precision::coarse,
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"match_weighted_slices_likelihood writes into the output it is given",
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
	const array spectrum_weights = make_operand(storages[5]);
	const array radial_weights = make_operand(storages[6]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<match_weighted_slices_likelihood_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() );

	const auto result = match_weighted_slices_likelihood(
		log_prior,
		images,
		volumes,
		transforms,
		shifts,
		spectrum_weights,
		radial_weights,
		gridding_window::linear(),
		context,
		&log_prior
	);

	CHECK( result.get_storage() == storages[0].get() );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"correlate_slices dispatches a correlate_slices_operation carrying the "
	"window over its eight inputs in order",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 8> storages;
	const array cross = make_operand(storages[0]);
	const array power = make_operand(storages[1]);
	const array images = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array volumes = make_operand(
		storages[3],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[4]);
	const array shifts = make_operand(storages[5]);
	const array weights = make_operand(storages[6]);
	const array radial_weights = make_operand(storages[7]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<correlate_slices_operation>(_1) )
		.WITH(
			has_window<correlate_slices_operation>(
				_1,
				gridding_profile::kaiser_bessel,
				2.0
			)
		)
		.WITH(
			has_precision<correlate_slices_operation>(
				_1,
				weight_precision::exact
			)
		)
		.WITH( _2.size() == 2 )
		.WITH( _3.size() == 8 )
		.LR_WITH( in_session(_4) )
		.WITH( storage_of(_2, 0) == nullptr )
		.WITH( storage_of(_2, 1) == nullptr )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 1) == storages[1].get() )
		.LR_WITH( storage_of(_3, 2) == storages[2].get() )
		.LR_WITH( storage_of(_3, 3) == storages[3].get() )
		.LR_WITH( storage_of(_3, 4) == storages[4].get() )
		.LR_WITH( storage_of(_3, 5) == storages[5].get() )
		.LR_WITH( storage_of(_3, 6) == storages[6].get() )
		.LR_WITH( storage_of(_3, 7) == storages[7].get() );

	correlate_slices(
		cross,
		power,
		images,
		volumes,
		transforms,
		shifts,
		weights,
		radial_weights,
		gridding_window::kaiser_bessel(2.0, 10.0),
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"correlate_slices dispatches the weight precision it is given",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 8> storages;
	const array cross = make_operand(storages[0]);
	const array power = make_operand(storages[1]);
	const array images = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array volumes = make_operand(
		storages[3],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[4]);
	const array shifts = make_operand(storages[5]);
	const array weights = make_operand(storages[6]);
	const array radial_weights = make_operand(storages[7]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH(
			has_precision<correlate_slices_operation>(
				_1,
				weight_precision::coarse
			)
		)
		.WITH(
			has_window<correlate_slices_operation>(
				_1,
				gridding_profile::triangle,
				1.0
			)
		)
		.LR_WITH( in_session(_4) );

	correlate_slices(
		cross,
		power,
		images,
		volumes,
		transforms,
		shifts,
		weights,
		radial_weights,
		gridding_window::linear(),
		weight_precision::coarse,
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"correlate_slices writes into the outputs it is given",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 8> storages;
	array cross = make_operand(storages[0]);
	array power = make_operand(storages[1]);
	const array images = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array volumes = make_operand(
		storages[3],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[4]);
	const array shifts = make_operand(storages[5]);
	const array weights = make_operand(storages[6]);
	const array radial_weights = make_operand(storages[7]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<correlate_slices_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == storages[0].get() )
		.LR_WITH( storage_of(_2, 1) == storages[1].get() )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 1) == storages[1].get() );

	const auto result = correlate_slices(
		cross,
		power,
		images,
		volumes,
		transforms,
		shifts,
		weights,
		radial_weights,
		gridding_window::linear(),
		context,
		&cross,
		&power
	);

	CHECK( result.first.get_storage() == storages[0].get() );
	CHECK( result.second.get_storage() == storages[1].get() );
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"correlate_weighted_slices dispatches a "
	"correlate_weighted_slices_operation carrying the window over its nine "
	"inputs in order",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 9> storages;
	const array cross = make_operand(storages[0]);
	const array power = make_operand(storages[1]);
	const array images = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array volumes = make_operand(
		storages[3],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[4]);
	const array shifts = make_operand(storages[5]);
	const array spectrum_weights = make_operand(storages[6]);
	const array weights = make_operand(storages[7]);
	const array radial_weights = make_operand(storages[8]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<correlate_weighted_slices_operation>(_1) )
		.WITH(
			has_window<correlate_weighted_slices_operation>(
				_1,
				gridding_profile::kaiser_bessel,
				2.0
			)
		)
		.WITH(
			has_precision<correlate_weighted_slices_operation>(
				_1,
				weight_precision::exact
			)
		)
		.WITH( _2.size() == 2 )
		.WITH( _3.size() == 9 )
		.LR_WITH( in_session(_4) )
		.WITH( storage_of(_2, 0) == nullptr )
		.WITH( storage_of(_2, 1) == nullptr )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 1) == storages[1].get() )
		.LR_WITH( storage_of(_3, 2) == storages[2].get() )
		.LR_WITH( storage_of(_3, 3) == storages[3].get() )
		.LR_WITH( storage_of(_3, 4) == storages[4].get() )
		.LR_WITH( storage_of(_3, 5) == storages[5].get() )
		.LR_WITH( storage_of(_3, 6) == storages[6].get() )
		.LR_WITH( storage_of(_3, 7) == storages[7].get() )
		.LR_WITH( storage_of(_3, 8) == storages[8].get() );

	correlate_weighted_slices(
		cross,
		power,
		images,
		volumes,
		transforms,
		shifts,
		spectrum_weights,
		weights,
		radial_weights,
		gridding_window::kaiser_bessel(2.0, 10.0),
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"correlate_weighted_slices dispatches the weight precision it is given",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 9> storages;
	const array cross = make_operand(storages[0]);
	const array power = make_operand(storages[1]);
	const array images = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array volumes = make_operand(
		storages[3],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[4]);
	const array shifts = make_operand(storages[5]);
	const array spectrum_weights = make_operand(storages[6]);
	const array weights = make_operand(storages[7]);
	const array radial_weights = make_operand(storages[8]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH(
			has_precision<correlate_weighted_slices_operation>(
				_1,
				weight_precision::coarse
			)
		)
		.WITH(
			has_window<correlate_weighted_slices_operation>(
				_1,
				gridding_profile::triangle,
				1.0
			)
		)
		.LR_WITH( in_session(_4) );

	correlate_weighted_slices(
		cross,
		power,
		images,
		volumes,
		transforms,
		shifts,
		spectrum_weights,
		weights,
		radial_weights,
		gridding_window::linear(),
		weight_precision::coarse,
		context
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"correlate_weighted_slices writes into the outputs it is given",
	"[em_alignment]"
)
{
	std::array<std::shared_ptr<mock_buffer>, 9> storages;
	array cross = make_operand(storages[0]);
	array power = make_operand(storages[1]);
	const array images = make_operand(
		storages[2],
		numerical_type::complex_float32
	);
	const array volumes = make_operand(
		storages[3],
		numerical_type::complex_float32
	);
	const array transforms = make_operand(storages[4]);
	const array shifts = make_operand(storages[5]);
	const array spectrum_weights = make_operand(storages[6]);
	const array weights = make_operand(storages[7]);
	const array radial_weights = make_operand(storages[8]);

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<correlate_weighted_slices_operation>(_1) )
		.LR_WITH( storage_of(_2, 0) == storages[0].get() )
		.LR_WITH( storage_of(_2, 1) == storages[1].get() )
		.LR_WITH( storage_of(_3, 0) == storages[0].get() )
		.LR_WITH( storage_of(_3, 1) == storages[1].get() );

	const auto result = correlate_weighted_slices(
		cross,
		power,
		images,
		volumes,
		transforms,
		shifts,
		spectrum_weights,
		weights,
		radial_weights,
		gridding_window::linear(),
		context,
		&cross,
		&power
	);

	CHECK( result.first.get_storage() == storages[0].get() );
	CHECK( result.second.get_storage() == storages[1].get() );
}
