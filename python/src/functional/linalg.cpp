// SPDX-License-Identifier: GPL-3.0-only

#include "linalg.hpp"

#include "../core/ndarray/array_ref_caster.hpp"

#include <rexlib/functional/linalg.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

#include <cstddef>

namespace rexlib
{

namespace nb = nanobind;

void bind_linalg(nb::module_ &m)
{
	m.def(
		"matmul", &rexlib::matmul,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"matvec", &rexlib::matvec,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"vecmat", &rexlib::vecmat,
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"vecdot",
		nb::overload_cast<
			const_array_ref,
			const_array_ref,
			std::ptrdiff_t,
			const execution_context&,
			array*
		>(&rexlib::vecdot),
		nb::arg("x"), nb::arg("y"), nb::arg("axis"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"vecdot",
		nb::overload_cast<
			const_array_ref,
			const_array_ref,
			const execution_context&,
			array*
		>(&rexlib::vecdot),
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"cross",
		nb::overload_cast<
			const_array_ref,
			const_array_ref,
			std::ptrdiff_t,
			const execution_context&,
			array*
		>(&rexlib::cross),
		nb::arg("x"), nb::arg("y"), nb::arg("axis"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"cross",
		nb::overload_cast<
			const_array_ref,
			const_array_ref,
			const execution_context&,
			array*
		>(&rexlib::cross),
		nb::arg("x"), nb::arg("y"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace rexlib
