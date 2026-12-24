// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_radial_average_kernel_factory.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_power_tally.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_value_tally.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_2d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_3d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_power_2d_operation.hpp> // editorconfig-checker-disable-line

#include "fixtures/half_spectrum_cases.hpp"

#include <complex>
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
