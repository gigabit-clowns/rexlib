// SPDX-License-Identifier: GPL-3.0-only

#include "reshaping.hpp"

#include "../core/ndarray/array_ref_caster.hpp"

#include <rexlib/functional/reshaping.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/span.hpp>

#include <nanobind/stl/vector.h>

#include <cstddef>
#include <vector>

namespace rexlib
{

namespace nb = nanobind;

namespace
{

using axis_list = std::vector<std::ptrdiff_t>;
using extent_list = std::vector<std::size_t>;

array py_permute_axes(array &x, const extent_list &order)
{
	return permute_axes(x, make_span(order));
}

array py_squeeze(array &x, const axis_list &axes)
{
	return squeeze(x, make_span(axes));
}

array py_broadcast_to(array &x, const extent_list &extents)
{
	return broadcast_to(x, make_span(extents));
}

array py_reshape(
	array &x,
	const extent_list &extents,
	const execution_context &context
)
{
	return reshape(x, make_span(extents), context);
}

array py_reshape_copy(
	const_array_ref x,
	const extent_list &extents,
	const execution_context &context,
	array *out
)
{
	return reshape_copy(x, make_span(extents), context, out);
}

} // anonymous namespace

void bind_reshaping(nb::module_ &m)
{
	m.def(
		"transpose",
		nb::overload_cast<array&>(&transpose),
		nb::arg("x")
	);
	m.def(
		"permute_axes", &py_permute_axes,
		nb::arg("x"), nb::arg("order")
	);
	m.def(
		"swap_axes",
		nb::overload_cast<array&, std::ptrdiff_t, std::ptrdiff_t>(
			&swap_axes
		),
		nb::arg("x"), nb::arg("axis1"), nb::arg("axis2")
	);
	m.def(
		"matrix_transpose",
		nb::overload_cast<array&>(&matrix_transpose),
		nb::arg("x")
	);
	m.def(
		"move_axis",
		nb::overload_cast<array&, std::ptrdiff_t, std::ptrdiff_t>(
			&move_axis
		),
		nb::arg("x"), nb::arg("source"), nb::arg("destination")
	);
	m.def(
		"matrix_diagonal",
		nb::overload_cast<array&, std::ptrdiff_t, std::ptrdiff_t>(
			&matrix_diagonal
		),
		nb::arg("x"), nb::arg("axis1"), nb::arg("axis2")
	);
	m.def(
		"squeeze", &py_squeeze,
		nb::arg("x"), nb::arg("axes")
	);
	m.def(
		"squeeze",
		nb::overload_cast<array&>(&squeeze),
		nb::arg("x")
	);
	m.def(
		"expand_dims",
		nb::overload_cast<array&, std::ptrdiff_t>(&expand_dims),
		nb::arg("x"), nb::arg("axis")
	);
	m.def(
		"broadcast_to", &py_broadcast_to,
		nb::arg("x"), nb::arg("extents")
	);
	m.def(
		"reshape", &py_reshape,
		nb::arg("x"), nb::arg("extents"), nb::arg("context")
	);
	m.def(
		"reshape_copy", &py_reshape_copy,
		nb::arg("x"), nb::arg("extents"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"flatten", &flatten,
		nb::arg("x"), nb::arg("context")
	);
	m.def(
		"flatten_copy", &flatten_copy,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace rexlib
