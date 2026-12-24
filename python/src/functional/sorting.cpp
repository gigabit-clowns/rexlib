// SPDX-License-Identifier: GPL-3.0-only

#include "sorting.hpp"

#include "../core/ndarray/array_ref_caster.hpp"

#include <rexlib/functional/sorting.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

#include <nanobind/stl/pair.h>

#include <cstddef>

namespace rexlib
{

namespace nb = nanobind;

void bind_sorting(nb::module_ &m)
{
	m.def(
		"sort", &rexlib::sort,
		nb::arg("x"), nb::arg("axis"),
		nb::arg("context"), nb::arg("out").none() = nb::none()
	);
	m.def(
		"argsort", &rexlib::argsort,
		nb::arg("x"), nb::arg("axis"),
		nb::arg("context"), nb::arg("out").none() = nb::none()
	);
	m.def(
		"top_k", &rexlib::top_k,
		nb::arg("x"), nb::arg("k"), nb::arg("axis"),
		nb::arg("context"),
		nb::arg("values_out").none() = nb::none(),
		nb::arg("indices_out").none() = nb::none()
	);
}

} // namespace rexlib
