// SPDX-License-Identifier: GPL-3.0-only

#include "complex.hpp"

#include "../core/ndarray/array_ref_caster.hpp"

#include <rexlib/functional/complex.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

namespace rexlib
{

namespace nb = nanobind;

void bind_complex(nb::module_ &m)
{
	m.def("real", &rexlib::real, nb::arg("x"));
	m.def("imag", &rexlib::imag, nb::arg("x"));
	m.def(
		"conjugate", &rexlib::conjugate,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"angle", &rexlib::angle,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace rexlib
