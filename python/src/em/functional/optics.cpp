// SPDX-License-Identifier: GPL-3.0-only

#include "optics.hpp"

#include "../../core/ndarray/array_ref_caster.hpp"

#include <rexlib/em/functional/optics.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

namespace rexlib
{
namespace em
{

namespace nb = nanobind;

void bind_optics(nb::module_ &m)
{
	m.def(
		"ctf_1d", &ctf_1d,
		nb::arg("parameters"), nb::arg("extent"),
		nb::arg("optics"), nb::arg("pixel_size"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"ctf_2d", &ctf_2d,
		nb::arg("parameters"), nb::arg("extent"),
		nb::arg("optics"), nb::arg("pixel_size"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace em
} // namespace rexlib
