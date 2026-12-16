// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <em/programs/reconstruction/insert_ctf_slices_launchers.hpp>
#include <em/programs/reconstruction/insert_slices_launchers.hpp>
#include <em/programs/reconstruction/insert_weighted_slices_launchers.hpp>
#include <em/skeletons/central_slice/slice_insertion_launchers.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/reconstruction/insert_ctf_slices_operation.hpp>
#include <rexlib/em/ops/reconstruction/insert_slices_operation.hpp>
#include <rexlib/em/ops/reconstruction/insert_weighted_slices_operation.hpp>

#include <array>
#include <cstddef>
#include <vector>

using namespace rexlib;

namespace
{

/// The stages of an insertion, one entry per real type: the prepare stage
/// with the gathers of every window and parity, null unless all are there.
using stage_table = std::array<
	cuda::slice_insertion_prepare_launcher,
	static_cast<std::size_t>(numerical_type::count)
>;

template <typename PrepareLaunchers>
stage_table make_stages()
{
	stage_table result{};
	for (std::size_t type = 0; type < result.size(); ++type)
	{
		const auto real_type = static_cast<numerical_type>(type);
		auto prepare = PrepareLaunchers::find(real_type);
		for (const auto profile : {
			em::gridding_profile::box,
			em::gridding_profile::triangle,
			em::gridding_profile::kaiser_bessel,
		})
		{
			for (const bool even : { false, true })
			{
				const auto gather =
					cuda::slice_insertion_gather_launchers::find(
						profile,
						real_type,
						even
					);
				// A gather without its prepare stage, or the reverse, is
				// a table that does not hold.
				CHECK( (gather == nullptr) == (prepare == nullptr) );
			}
		}
		result[type] = prepare;
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"the stages of insert_slices should be those of the types it takes",
	"[reconstruction][launch_table]"
)
{
	// Accumulators of 8, two slices of 4, their transforms, shifts, weights
	// and radial weights.
	const auto count = cuda::check_launch_table_of_inputs(
		em::insert_slices_operation(em::gridding_window::linear()),
		make_stages<cuda::insert_slices_prepare_launchers>(),
		[] (numerical_type pivot)
		{
			const auto complex = pivot == numerical_type::float32
				? numerical_type::complex_float32
				: numerical_type::complex_float64;
			return std::vector<numerical_type>{
				complex, pivot, complex, pivot, pivot, pivot, pivot
			};
		},
		{
			{ 8, 8, 5 }, { 8, 8, 5 }, { 2, 4, 3 }, { 2, 3, 4 }, { 2, 2 },
			{ 2 }, { 2, 3 }
		}
	);

	// float32 and float64.
	CHECK( count == 2 );
}

TEST_CASE(
	"the stages of insert_weighted_slices should be those of the types it "
	"takes",
	"[reconstruction][launch_table]"
)
{
	// As insert_slices, with the weights of the frequencies of the two
	// slices after them.
	const auto count = cuda::check_launch_table_of_inputs(
		em::insert_weighted_slices_operation(em::gridding_window::linear()),
		make_stages<cuda::insert_weighted_slices_prepare_launchers>(),
		[] (numerical_type pivot)
		{
			const auto complex = pivot == numerical_type::float32
				? numerical_type::complex_float32
				: numerical_type::complex_float64;
			return std::vector<numerical_type>{
				complex, pivot, complex, pivot, pivot, pivot, pivot, pivot
			};
		},
		{
			{ 8, 8, 5 }, { 8, 8, 5 }, { 2, 4, 3 }, { 2, 4, 3 }, { 2, 3, 4 },
			{ 2, 2 }, { 2 }, { 2, 3 }
		}
	);

	// float32 and float64.
	CHECK( count == 2 );
}

TEST_CASE(
	"the stages of insert_ctf_slices should be those of the types it takes",
	"[reconstruction][launch_table]"
)
{
	// As insert_slices, with the CTF parameters of the two slices after the
	// shifts.
	const auto count = cuda::check_launch_table_of_inputs(
		em::insert_ctf_slices_operation(
			em::gridding_window::linear(),
			em::ctf_optics(300.0, 2.7, 0.1),
			1.0
		),
		make_stages<cuda::insert_ctf_slices_prepare_launchers>(),
		[] (numerical_type pivot)
		{
			const auto complex = pivot == numerical_type::float32
				? numerical_type::complex_float32
				: numerical_type::complex_float64;
			return std::vector<numerical_type>{
				complex, pivot, complex, pivot, pivot, pivot, pivot, pivot
			};
		},
		{
			{ 8, 8, 5 }, { 8, 8, 5 }, { 2, 4, 3 }, { 2, 3, 4 }, { 2, 2 },
			{ 2, 4 }, { 2 }, { 2, 3 }
		}
	);

	// float32 and float64.
	CHECK( count == 2 );
}
