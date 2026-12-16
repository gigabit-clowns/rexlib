// SPDX-License-Identifier: GPL-3.0-only

#include "array_wait.hpp"

#include "array_ref_caster.hpp"

#include <rexlib/core/ndarray/array_wait.hpp>

namespace rexlib
{

namespace nb = nanobind;

void bind_array_wait(nb::module_ &m)
{
	m.def(
		"wait",
		&rexlib::wait,
		nb::arg("array"),
		nb::call_guard<nb::gil_scoped_release>()
	);
}

} // namespace rexlib
