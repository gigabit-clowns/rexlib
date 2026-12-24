// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <em/programs/spectrum/radial_half_spectrum_2d_launchers.hpp>
#include <em/programs/spectrum/radial_half_spectrum_3d_launchers.hpp>
#include <em/programs/spectrum/resize_half_spectrum_2d_launchers.hpp>
#include <em/programs/spectrum/resize_half_spectrum_3d_launchers.hpp>
#include <em/programs/spectrum/translate_half_spectrum_2d_launchers.hpp>
#include <em/skeletons/half_spectrum_radial/half_spectrum_radial_average_launchers.hpp> // editorconfig-checker-disable-line
#include <loops/element_index_tags.hpp>
#include <skeletons/elementwise/parametric_functor_elementwise_launchers.hpp>

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_radial_count_2d_functor.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_radial_count_3d_functor.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_correlation_2d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_correlation_3d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_count_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_count_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_cross_power_2d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_cross_power_3d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_power_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_power_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/radial_half_spectrum_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/radial_half_spectrum_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/translate_half_spectrum_2d_operation.hpp>

#include <cstddef>
#include <vector>

using namespace rexlib;

namespace rexlib
{
namespace cuda
{

/// An entry of the table of a radial average holds a launcher when it has
/// its launch functions, all of them, and the size of what they share.
template <std::size_t Inputs>
bool has_launcher(const half_spectrum_radial_average_launcher<Inputs> &launcher)
{
	const bool has_sum = launcher.sum_slabs != nullptr;
	CHECK( (launcher.fold_slabs != nullptr) == has_sum );
	CHECK( (launcher.partial_size != 0) == has_sum );
	return has_sum;
}

} // namespace cuda
} // namespace rexlib

TEST_CASE(
	"the launchers of translate_half_spectrum_2d should be those of the "
	"types it takes",
	"[spectrum][launch_table]"
)
{
	// The spectrum of an image of 4 by 4 pixels and its shift.
	const auto count = cuda::check_launch_table_of_inputs(
		em::translate_half_spectrum_2d_operation(),
		cuda::translate_half_spectrum_2d_launchers::get(),
		[] (numerical_type pivot)
		{
			// The complex type of the pivot, or the pivot where it has none.
			const auto spectrum = make_complex(pivot);
			return std::vector<numerical_type>{
				spectrum == numerical_type::unknown ? pivot : spectrum,
				pivot
			};
		},
		{ { 4, 3 }, { 2 } }
	);

	// Shifts of float32 and float64.
	CHECK( count == 2 );
}

TEST_CASE(
	"the launchers of resize_half_spectrum_2d and resize_half_spectrum_3d "
	"should be those of the types they take",
	"[spectrum][launch_table]"
)
{
	const auto same_type = [] (numerical_type pivot)
	{
		return std::vector<numerical_type>{ pivot };
	};

	// The spectrum of an image or a volume of 4 samples per axis, resized to
	// 6, of the three complex types: elements are copied as they are stored.
	CHECK(
		cuda::check_launch_table(
			em::resize_half_spectrum_2d_operation(6),
			cuda::resize_half_spectrum_2d_launchers::get(),
			same_type,
			{ 4, 3 }
		) == 3
	);
	CHECK(
		cuda::check_launch_table(
			em::resize_half_spectrum_3d_operation(6),
			cuda::resize_half_spectrum_3d_launchers::get(),
			same_type,
			{ 4, 4, 3 }
		) == 3
	);
}

TEST_CASE(
	"the launchers of radial_half_spectrum_2d and radial_half_spectrum_3d "
	"should be those of the types they take",
	"[spectrum][launch_table]"
)
{
	const auto same_type = [] (numerical_type pivot)
	{
		return std::vector<numerical_type>{ pivot };
	};

	// The profile of an image or a volume of 8 samples per axis.
	CHECK(
		cuda::check_launch_table(
			em::radial_half_spectrum_2d_operation(8),
			cuda::radial_half_spectrum_2d_launchers::get(),
			same_type,
			{ 5 }
		) == 2
	);
	CHECK(
		cuda::check_launch_table(
			em::radial_half_spectrum_3d_operation(8),
			cuda::radial_half_spectrum_3d_launchers::get(),
			same_type,
			{ 5 }
		) == 2
	);
}

TEST_CASE(
	"the launchers of half_spectrum_radial_average_2d and "
	"half_spectrum_radial_average_3d should be those of the types they take",
	"[spectrum][launch_table]"
)
{
	const auto same_type = [] (numerical_type pivot)
	{
		return std::vector<numerical_type>{ pivot };
	};

	// The half spectrum of an image or a volume of 8 samples per axis:
	// float32 and float64.
	CHECK(
		cuda::check_launch_table(
			em::half_spectrum_radial_average_2d_operation(),
			cuda::half_spectrum_radial_average_launchers<
				em::half_spectrum_radial_average_2d_operation,
				cuda::half_spectrum_value_tally,
				2
			>::get(),
			same_type,
			{ 8, 5 }
		) == 2
	);
	CHECK(
		cuda::check_launch_table(
			em::half_spectrum_radial_average_3d_operation(),
			cuda::half_spectrum_radial_average_launchers<
				em::half_spectrum_radial_average_3d_operation,
				cuda::half_spectrum_value_tally,
				3
			>::get(),
			same_type,
			{ 8, 8, 5 }
		) == 2
	);
}

TEST_CASE(
	"the binders of half_spectrum_radial_count_2d and "
	"half_spectrum_radial_count_3d should be those of the types they take",
	"[spectrum][launch_table]"
)
{
	const auto no_inputs = [] (numerical_type /*pivot*/)
	{
		return std::vector<numerical_type>();
	};

	// Counts in float32 and float64.
	CHECK(
		cuda::check_launch_table(
			em::half_spectrum_radial_count_2d_operation(8),
			cuda::parametric_functor_elementwise_launchers<
				em::half_spectrum_radial_count_2d_operation,
				portable::half_spectrum_radial_count_2d_functor,
				cuda::core_index_tag,
				std::size_t
			>::get(),
			no_inputs
		) == 2
	);
	CHECK(
		cuda::check_launch_table(
			em::half_spectrum_radial_count_3d_operation(8),
			cuda::parametric_functor_elementwise_launchers<
				em::half_spectrum_radial_count_3d_operation,
				portable::half_spectrum_radial_count_3d_functor,
				cuda::core_index_tag,
				std::size_t
			>::get(),
			no_inputs
		) == 2
	);
}

TEST_CASE(
	"the launchers of half_spectrum_radial_power_2d and "
	"half_spectrum_radial_power_3d should be those of the types they take",
	"[spectrum][launch_table]"
)
{
	const auto same_type = [] (numerical_type pivot)
	{
		return std::vector<numerical_type>{ pivot };
	};

	// The half spectrum of an image or a volume of 8 samples per axis:
	// complex64 and complex128.
	CHECK(
		cuda::check_launch_table(
			em::half_spectrum_radial_power_2d_operation(),
			cuda::half_spectrum_radial_average_launchers<
				em::half_spectrum_radial_power_2d_operation,
				cuda::half_spectrum_power_tally,
				2
			>::get(),
			same_type,
			{ 8, 5 }
		) == 2
	);
	CHECK(
		cuda::check_launch_table(
			em::half_spectrum_radial_power_3d_operation(),
			cuda::half_spectrum_radial_average_launchers<
				em::half_spectrum_radial_power_3d_operation,
				cuda::half_spectrum_power_tally,
				3
			>::get(),
			same_type,
			{ 8, 8, 5 }
		) == 2
	);
}

TEST_CASE(
	"the launchers of half_spectrum_radial_cross_power_2d and "
	"half_spectrum_radial_cross_power_3d should be those of the types they "
	"take",
	"[spectrum][launch_table]"
)
{
	const auto both_types = [] (numerical_type pivot)
	{
		return std::vector<numerical_type>{ pivot, pivot };
	};

	// Half spectra of images or volumes of 8 samples per axis: complex64
	// and complex128.
	CHECK(
		cuda::check_launch_table(
			em::half_spectrum_radial_cross_power_2d_operation(),
			cuda::half_spectrum_radial_average_launchers<
				em::half_spectrum_radial_cross_power_2d_operation,
				cuda::half_spectrum_cross_power_tally,
				2
			>::get(),
			both_types,
			{ 8, 5 }
		) == 2
	);
	CHECK(
		cuda::check_launch_table(
			em::half_spectrum_radial_cross_power_3d_operation(),
			cuda::half_spectrum_radial_average_launchers<
				em::half_spectrum_radial_cross_power_3d_operation,
				cuda::half_spectrum_cross_power_tally,
				3
			>::get(),
			both_types,
			{ 8, 8, 5 }
		) == 2
	);
}

TEST_CASE(
	"the launchers of half_spectrum_radial_correlation_2d and "
	"half_spectrum_radial_correlation_3d should be those of the types they "
	"take",
	"[spectrum][launch_table]"
)
{
	const auto both_types = [] (numerical_type pivot)
	{
		return std::vector<numerical_type>{ pivot, pivot };
	};

	// Half spectra of images or volumes of 8 samples per axis: complex64
	// and complex128.
	CHECK(
		cuda::check_launch_table(
			em::half_spectrum_radial_correlation_2d_operation(),
			cuda::half_spectrum_radial_average_launchers<
				em::half_spectrum_radial_correlation_2d_operation,
				cuda::half_spectrum_correlation_tally,
				2
			>::get(),
			both_types,
			{ 8, 5 }
		) == 2
	);
	CHECK(
		cuda::check_launch_table(
			em::half_spectrum_radial_correlation_3d_operation(),
			cuda::half_spectrum_radial_average_launchers<
				em::half_spectrum_radial_correlation_3d_operation,
				cuda::half_spectrum_correlation_tally,
				3
			>::get(),
			both_types,
			{ 8, 8, 5 }
		) == 2
	);
}
