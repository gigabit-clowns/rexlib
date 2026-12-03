// SPDX-License-Identifier: GPL-3.0-only

#include "compare.hpp"

#include "../core/ndarray/array_ref_caster.hpp"

#include <rexlib/functional/compare.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

namespace rexlib
{

namespace nb = nanobind;

void bind_compare(nb::module_ &m)
{
	m.def(
		"equal", &rexlib::equal,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"not_equal", &rexlib::not_equal,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"less", &rexlib::less,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"less_equal", &rexlib::less_equal,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"greater", &rexlib::greater,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"greater_equal", &rexlib::greater_equal,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace rexlib
