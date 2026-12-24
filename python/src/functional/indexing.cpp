// SPDX-License-Identifier: GPL-3.0-only

#include "indexing.hpp"

#include "../core/ndarray/array_ref_caster.hpp"

#include <rexlib/functional/indexing.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

#include <cstddef>

namespace rexlib
{

namespace nb = nanobind;

void bind_indexing(nb::module_ &m)
{
	m.def(
		"take_along_axis", &rexlib::take_along_axis,
		nb::arg("x"), nb::arg("indices"), nb::arg("axis"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"add_along_axis", &rexlib::add_along_axis,
		nb::arg("x"), nb::arg("indices"), nb::arg("values"), nb::arg("axis"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace rexlib
