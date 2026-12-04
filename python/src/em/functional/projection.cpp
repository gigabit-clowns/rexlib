// SPDX-License-Identifier: GPL-3.0-only

#include "projection.hpp"

#include "../../core/ndarray/array_ref_caster.hpp"

#include <rexlib/em/functional/projection.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

namespace rexlib
{
namespace em
{

namespace nb = nanobind;

void bind_projection(nb::module_ &m)
{
	m.def(
		"extract_slices", &extract_slices,
		nb::arg("volume"), nb::arg("transforms"), nb::arg("radial_weights"),
		nb::arg("extent"), nb::arg("window"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
}

} // namespace em
} // namespace rexlib
