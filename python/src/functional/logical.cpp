// SPDX-License-Identifier: GPL-3.0-only

#include "logical.hpp"

#include "../core/ndarray/array_ref_caster.hpp"

#include <rexlib/functional/logical.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

namespace rexlib
{

namespace nb = nanobind;

void bind_logical(nb::module_ &m)
{
	m.def(
		"logical_and", &rexlib::logical_and,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"logical_or", &rexlib::logical_or,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"logical_xor", &rexlib::logical_xor,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"logical_not", &rexlib::logical_not,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"is_nan", &rexlib::is_nan,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"is_inf", &rexlib::is_inf,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"is_finite", &rexlib::is_finite,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace rexlib
