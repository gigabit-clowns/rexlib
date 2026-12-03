// SPDX-License-Identifier: GPL-3.0-only

#include "view.hpp"

#include "../core/layout/dynamic_subscript_caster.hpp"

#include <rexlib/functional/view.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/span.hpp>

#include <nanobind/stl/vector.h>

#include <vector>

namespace rexlib
{

namespace nb = nanobind;

namespace
{

array py_subarray(
	array &input,
	const std::vector<dynamic_subscript> &subscripts
)
{
	return subarray(input, make_span(subscripts));
}

} // anonymous namespace

void bind_view(nb::module_ &m)
{
	m.def(
		"subarray", &py_subarray,
		nb::arg("input"), nb::arg("subscripts")
	);
}

} // namespace rexlib
