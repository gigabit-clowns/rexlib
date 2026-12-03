// SPDX-License-Identifier: GPL-3.0-only

#include "random.hpp"

#include "../core/ndarray/array_ref_caster.hpp"

#include <rexlib/functional/random.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

namespace rexlib
{

namespace nb = nanobind;

void bind_random(nb::module_ &m)
{
	m.def(
		"make_key", &rexlib::make_key,
		nb::arg("seed"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def("entropy_seed", &rexlib::entropy_seed);
	m.def(
		"fold_in_key", &rexlib::fold_in_key,
		nb::arg("key"), nb::arg("data"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"split_key", &rexlib::split_key,
		nb::arg("key"), nb::arg("count"), nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace rexlib
