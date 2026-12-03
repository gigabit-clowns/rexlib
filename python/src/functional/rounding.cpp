// SPDX-License-Identifier: GPL-3.0-only

#include "rounding.hpp"

#include "../core/ndarray/array_ref_caster.hpp"

#include <rexlib/functional/rounding.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

namespace rexlib
{

namespace nb = nanobind;

void bind_rounding(nb::module_ &m)
{
	m.def(
		"floor", &rexlib::floor,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"ceil", &rexlib::ceil,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"trunc", &rexlib::trunc,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"round", &rexlib::round,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace rexlib
