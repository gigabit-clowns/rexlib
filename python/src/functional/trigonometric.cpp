// SPDX-License-Identifier: GPL-3.0-only

#include "trigonometric.hpp"

#include "../core/ndarray/array_ref_caster.hpp"

#include <rexlib/functional/trigonometric.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

#include <nanobind/stl/pair.h>

namespace rexlib
{

namespace nb = nanobind;

void bind_trigonometric(nb::module_ &m)
{
	m.def(
		"sin", &rexlib::sin,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"cos", &rexlib::cos,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"tan", &rexlib::tan,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"asin", &rexlib::asin,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"acos", &rexlib::acos,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"atan", &rexlib::atan,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"sinh", &rexlib::sinh,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"cosh", &rexlib::cosh,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"tanh", &rexlib::tanh,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"asinh", &rexlib::asinh,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"acosh", &rexlib::acosh,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"atanh", &rexlib::atanh,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"atan2", &rexlib::atan2,
		nb::arg("y"), nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"hypot", &rexlib::hypot,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"degrees", &rexlib::degrees,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"radians", &rexlib::radians,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"sincos", &rexlib::sincos,
		nb::arg("x"), nb::arg("context"),
		nb::arg("sine").none() = nb::none(),
		nb::arg("cosine").none() = nb::none()
	);
}

} // namespace rexlib
