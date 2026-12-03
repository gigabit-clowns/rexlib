// SPDX-License-Identifier: GPL-3.0-only

#include "slice.hpp"

#include <rexlib/core/layout/slice.hpp>

#include <nanobind/operators.h>
#include <nanobind/stl/string.h>

#include <sstream>
#include <string>

namespace rexlib
{

namespace nb = nanobind;

static std::string to_repr(const slice &s)
{
	std::ostringstream oss;
	oss << "Slice(start=" << s.get_start()
		<< ", count=" << s.get_count()
		<< ", step=" << s.get_step() << ")";
	return oss.str();
}

slice_class declare_slice(nb::module_ &m)
{
	return slice_class(m, "Slice");
}

void define_slice(slice_class &c)
{
	c
		.def(
			nb::init<
				slice::start_type,
				slice::count_type,
				slice::step_type
			>(),
			nb::arg("start"), nb::arg("count"), nb::arg("step")
		)
		.def(nb::self == nb::self)
		.def(nb::self != nb::self)
		.def("__repr__", &to_repr)
		.def_prop_rw("start", &slice::get_start, &slice::set_start)
		.def_prop_rw("count", &slice::get_count, &slice::set_count)
		.def_prop_rw("step", &slice::get_step, &slice::set_step);

	c.attr("__hash__") = nb::none();
}

} // namespace rexlib
