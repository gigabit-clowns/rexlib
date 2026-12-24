// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/half_spectrum_resize/half_spectrum_resize_kernel_factory.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_3d_operation.hpp>

#include "../half_spectrum_radial/fixtures/half_spectrum_cases.hpp"

#include <complex>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

TEST_CASE(
	"half_spectrum_resize_kernel_factory should make the kernel of the half "
	"spectrum of an image",
	"[half_spectrum_resize_kernel_factory]"
)
{
	using operation_type = em::resize_half_spectrum_2d_operation;
	using element_type = std::complex<double>;
	const auto plan = make_core_plan<operation_type>(
		{ 4, 3 }, { 2, 2 }, no_index_tag()
	);
	const half_spectrum_resize_kernel_factory factory{};

	const auto kernel = factory(
		operation_type(4),
		type_list<element_type>(),
		type_list<element_type>(),
		plan
	);

	const std::vector<element_type> spectrum = { 1.0, 2.0, 3.0, 4.0 };
	std::vector<element_type> resized(12, -1.0);
	kernel(plan, loop_schedule(), resized.data(), spectrum.data());

	// The second row of the spectrum is the frequency -1, the last row of
	// the result.
	CHECK( kernel.get_element_cost() == 12 );
	CHECK(
		resized ==
		std::vector<element_type>{
			1.0, 2.0, 0.0,
			0.0, 0.0, 0.0,
			0.0, 0.0, 0.0,
			3.0, 4.0, 0.0
		}
	);
}

TEST_CASE(
	"half_spectrum_resize_kernel_factory should make the kernel of the half "
	"spectrum of a volume",
	"[half_spectrum_resize_kernel_factory]"
)
{
	using operation_type = em::resize_half_spectrum_3d_operation;
	using element_type = std::complex<float>;
	const auto plan = make_core_plan<operation_type>(
		{ 1, 1, 1 }, { 4, 4, 3 }, no_index_tag()
	);
	const half_spectrum_resize_kernel_factory factory{};

	const auto kernel = factory(
		operation_type(1),
		type_list<element_type>(),
		type_list<element_type>(),
		plan
	);

	std::vector<element_type> spectrum(48, 3.0F);
	spectrum[0] = 7.0F;
	element_type resized;
	kernel(plan, loop_schedule(), &resized, spectrum.data());

	CHECK( kernel.get_element_cost() == 1 );
	CHECK( resized == element_type(7.0F) );
}
