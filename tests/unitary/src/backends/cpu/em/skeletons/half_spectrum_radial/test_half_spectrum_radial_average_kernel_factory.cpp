// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_radial_average_kernel_factory.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_cross_power_tally.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_power_tally.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_value_tally.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_2d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_3d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_cross_power_2d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_power_2d_operation.hpp> // editorconfig-checker-disable-line

#include "fixtures/half_spectrum_cases.hpp"

#include <complex>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

TEST_CASE(
	"half_spectrum_radial_average_kernel_factory should make the kernel of "
	"the half spectrum of a volume",
	"[half_spectrum_radial_average_kernel_factory]"
)
{
	using operation_type = em::half_spectrum_radial_average_3d_operation;
	const auto plan = make_core_plan<operation_type>(
		{ 3 }, { 4, 4, 3 }, no_index_tag()
	);
	const half_spectrum_radial_average_kernel_factory<
		half_spectrum_value_tally
	> factory{};

	const auto kernel = factory(
		operation_type(),
		type_list<double>(),
		type_list<double>(),
		plan
	);

	CHECK( kernel.get_element_cost() == 48 );
	CHECK( kernel.get_slab_count() == 4 );

	const std::vector<double> spectrum(48, 3.0);
	std::vector<double> average(3, -1.0);
	kernel(plan, loop_schedule(), average.data(), spectrum.data());

	CHECK( average == std::vector<double>(3, 3.0) );
}

TEST_CASE(
	"half_spectrum_radial_average_kernel_factory should make the kernel of "
	"the half spectrum of an image",
	"[half_spectrum_radial_average_kernel_factory]"
)
{
	using operation_type = em::half_spectrum_radial_average_2d_operation;
	const auto plan = make_core_plan<operation_type>(
		{ 5 }, { 9, 5 }, no_index_tag()
	);
	const half_spectrum_radial_average_kernel_factory<
		half_spectrum_value_tally
	> factory{};

	const auto kernel = factory(
		operation_type(),
		type_list<float>(),
		type_list<float>(),
		plan
	);

	CHECK( kernel.get_element_cost() == 45 );
	CHECK( kernel.get_slab_count() == 3 );

	const std::vector<float> spectrum(45, 3.0F);
	std::vector<float> average(5, -1.0F);
	kernel(plan, loop_schedule(), average.data(), spectrum.data());

	CHECK( average == std::vector<float>(5, 3.0F) );
}

TEST_CASE(
	"half_spectrum_radial_average_kernel_factory should make a kernel with "
	"its tally and the types of the operands",
	"[half_spectrum_radial_average_kernel_factory]"
)
{
	using operation_type = em::half_spectrum_radial_power_2d_operation;
	const auto plan = make_core_plan<operation_type>(
		{ 5 }, { 9, 5 }, no_index_tag()
	);
	const half_spectrum_radial_average_kernel_factory<
		half_spectrum_power_tally
	> factory{};

	const auto kernel = factory(
		operation_type(),
		type_list<float>(),
		type_list<std::complex<float>>(),
		plan
	);

	const std::vector<std::complex<float>> spectrum(45, { 3.0F, -4.0F });
	std::vector<float> power(5, -1.0F);
	kernel(plan, loop_schedule(), power.data(), spectrum.data());

	CHECK( power == std::vector<float>(5, 25.0F) );
}

TEST_CASE(
	"half_spectrum_radial_average_kernel_factory should make a kernel of as "
	"many half spectra as the operation has, each with its own core",
	"[half_spectrum_radial_average_kernel_factory]"
)
{
	using operation_type = em::half_spectrum_radial_cross_power_2d_operation;
	using complex_type = std::complex<float>;

	// The second half spectrum lies with its axes exchanged.
	const std::vector<std::size_t> extents = { 3, 2 };
	const std::vector<std::size_t> exchanged = { 2, 3 };
	const auto plan = make_strided_core_plan<operation_type>(
		{ 2 },
		{
			strided_layout::make_contiguous_layout(make_span(extents)),
			strided_layout::make_contiguous_layout(make_span(exchanged))
				.matrix_transpose()
		},
		no_index_tag()
	);
	const half_spectrum_radial_average_kernel_factory<
		half_spectrum_cross_power_tally
	> factory{};

	const auto kernel = factory(
		operation_type(),
		type_list<float>(),
		type_list<complex_type, complex_type>(),
		plan
	);

	// The frequency 0 is in the shell 0, and the others are in the shell 1.
	const std::vector<complex_type> first = {
		{ 2.0F, 1.0F }, { 0.0F, 3.0F },
		{ 0.0F, 0.0F }, { 0.0F, 0.0F },
		{ 0.0F, 0.0F }, { 0.0F, 0.0F }
	};
	const std::vector<complex_type> second = {
		{ 5.0F, -4.0F }, { 9.0F, 9.0F }, { 9.0F, 9.0F },
		{ 7.0F, 4.0F }, { 9.0F, 9.0F }, { 9.0F, 9.0F }
	};
	std::vector<float> power(2, -1.0F);
	kernel(
		plan, loop_schedule(), power.data(), first.data(), second.data()
	);

	// Twice 3 by 4, over the 8 frequencies of the shell 1.
	CHECK( power == std::vector<float>{ 6.0F, 3.0F } );
}
