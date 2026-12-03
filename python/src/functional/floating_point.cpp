// SPDX-License-Identifier: GPL-3.0-only

#include "floating_point.hpp"

#include "../core/ndarray/array_ref_caster.hpp"

#include <rexlib/functional/floating_point.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

namespace rexlib
{

namespace nb = nanobind;

void bind_floating_point(nb::module_ &m)
{
	m.def(
		"sign_bit", &rexlib::sign_bit,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"copysign", &rexlib::copysign,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace rexlib
