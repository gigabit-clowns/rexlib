// SPDX-License-Identifier: GPL-3.0-only

#include "bitwise.hpp"

#include "../core/ndarray/array_ref_caster.hpp"

#include <rexlib/functional/bitwise.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

namespace rexlib
{

namespace nb = nanobind;

void bind_bitwise(nb::module_ &m)
{
	m.def(
		"bitwise_and", &rexlib::bitwise_and,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"bitwise_or", &rexlib::bitwise_or,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"bitwise_xor", &rexlib::bitwise_xor,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"bitwise_not", &rexlib::bitwise_not,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"left_shift", &rexlib::left_shift,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"right_shift", &rexlib::right_shift,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace rexlib
