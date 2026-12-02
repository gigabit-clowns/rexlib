// SPDX-License-Identifier: GPL-3.0-only

#include "power.hpp"

#include "../core/ndarray/array_ref_caster.hpp"

#include <rexlib/functional/power.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

namespace rexlib
{

namespace nb = nanobind;

void bind_power(nb::module_ &m)
{
	m.def(
		"power", &rexlib::power,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"square", &rexlib::square,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"reciprocal", &rexlib::reciprocal,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"sqrt", &rexlib::sqrt,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"cbrt", &rexlib::cbrt,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"exp", &rexlib::exp,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"exp2", &rexlib::exp2,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"expm1", &rexlib::expm1,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"log", &rexlib::log,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"log2", &rexlib::log2,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"log10", &rexlib::log10,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"log1p", &rexlib::log1p,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace rexlib
