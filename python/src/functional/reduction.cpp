// SPDX-License-Identifier: GPL-3.0-only

#include "reduction.hpp"

#include "../core/ndarray/array_ref_caster.hpp"

#include <rexlib/functional/reduction.hpp>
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

using axes_reduction = array (*)(
	const_array_ref,
	span<const std::ptrdiff_t>,
	bool,
	const execution_context&,
	array*
);

using whole_reduction = array (*)(
	const_array_ref,
	const execution_context&,
	array*
);

// Takes the axes as a list.
template <axes_reduction Reduction>
array reduce_axes(
	const_array_ref x,
	const axis_list &axes,
	bool keep_dimensions,
	const execution_context &context,
	array *out
)
{
	return Reduction(x, make_span(axes), keep_dimensions, context, out);
}

// Binds both overloads of a reduction under one name.
template <axes_reduction AlongAxes, whole_reduction Whole>
void def_reduction(nb::module_ &m, const char *name)
{
	m.def(
		name, &reduce_axes<AlongAxes>,
		nb::arg("x"), nb::arg("axes"), nb::arg("keep_dimensions"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		name, Whole,
		nb::arg("x"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // anonymous namespace

void bind_reduction(nb::module_ &m)
{
	def_reduction<&rexlib::sum, &rexlib::sum>(m, "sum");
	def_reduction<&rexlib::product, &rexlib::product>(m, "product");
	def_reduction<&rexlib::amin, &rexlib::amin>(m, "amin");
	def_reduction<&rexlib::amax, &rexlib::amax>(m, "amax");
	def_reduction<&rexlib::all, &rexlib::all>(m, "all");
	def_reduction<&rexlib::any, &rexlib::any>(m, "any");
	def_reduction<&rexlib::argmin, &rexlib::argmin>(m, "argmin");
	def_reduction<&rexlib::argmax, &rexlib::argmax>(m, "argmax");
	def_reduction<&rexlib::count_nonzero, &rexlib::count_nonzero>(
		m, "count_nonzero"
	);
	def_reduction<&rexlib::mean, &rexlib::mean>(m, "mean");
	def_reduction<&rexlib::logsumexp, &rexlib::logsumexp>(m, "logsumexp");
	m.def(
		"cumulative_sum", &rexlib::cumulative_sum,
		nb::arg("x"), nb::arg("axis"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace rexlib
