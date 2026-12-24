// SPDX-License-Identifier: GPL-3.0-only

#include "spectrum.hpp"

#include "../../core/ndarray/array_ref_caster.hpp"

#include <rexlib/em/functional/spectrum.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

namespace rexlib
{
namespace em
{

namespace nb = nanobind;

void bind_spectrum(nb::module_ &m)
{
	m.def(
		"half_spectrum_radial_average_2d", &half_spectrum_radial_average_2d,
		nb::arg("spectrum"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"half_spectrum_radial_average_3d", &half_spectrum_radial_average_3d,
		nb::arg("spectrum"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"half_spectrum_radial_count_2d", &half_spectrum_radial_count_2d,
		nb::arg("extent"), nb::arg("data_type"), nb::arg("affinity"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"half_spectrum_radial_count_3d", &half_spectrum_radial_count_3d,
		nb::arg("extent"), nb::arg("data_type"), nb::arg("affinity"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"half_spectrum_radial_power_2d", &half_spectrum_radial_power_2d,
		nb::arg("spectrum"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"half_spectrum_radial_power_3d", &half_spectrum_radial_power_3d,
		nb::arg("spectrum"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"half_spectrum_radial_cross_power_2d",
		&half_spectrum_radial_cross_power_2d,
		nb::arg("a"), nb::arg("b"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"half_spectrum_radial_cross_power_3d",
		&half_spectrum_radial_cross_power_3d,
		nb::arg("a"), nb::arg("b"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"half_spectrum_radial_correlation_2d",
		&half_spectrum_radial_correlation_2d,
		nb::arg("a"), nb::arg("b"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"half_spectrum_radial_correlation_3d",
		&half_spectrum_radial_correlation_3d,
		nb::arg("a"), nb::arg("b"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"radial_half_spectrum_2d", &radial_half_spectrum_2d,
		nb::arg("profile"), nb::arg("extent"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"radial_half_spectrum_3d", &radial_half_spectrum_3d,
		nb::arg("profile"), nb::arg("extent"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"resize_half_spectrum_2d", &resize_half_spectrum_2d,
		nb::arg("spectrum"), nb::arg("extent"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"resize_half_spectrum_3d", &resize_half_spectrum_3d,
		nb::arg("spectrum"), nb::arg("extent"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"translate_half_spectrum_2d", &translate_half_spectrum_2d,
		nb::arg("spectrum"), nb::arg("shift"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace em
} // namespace rexlib
