// SPDX-License-Identifier: GPL-3.0-only

#include "selection.hpp"

#include "../core/ndarray/array_ref_caster.hpp"

#include <rexlib/functional/selection.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

namespace rexlib
{

namespace nb = nanobind;

void bind_selection(nb::module_ &m)
{
	m.def(
		"where", &rexlib::where,
		nb::arg("condition"), nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"clip", &rexlib::clip,
		nb::arg("x"), nb::arg("lower"), nb::arg("upper"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"maximum", &rexlib::maximum,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"minimum", &rexlib::minimum,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace rexlib
