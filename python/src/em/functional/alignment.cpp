// SPDX-License-Identifier: GPL-3.0-only

#include "alignment.hpp"

#include "../../core/ndarray/array_ref_caster.hpp"

#include <rexlib/em/functional/alignment.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/parameters/weight_precision.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>

#include <nanobind/stl/pair.h>

namespace rexlib
{
namespace em
{

namespace nb = nanobind;

void bind_alignment(nb::module_ &m)
{
	m.def(
		"match_slices_likelihood",
		nb::overload_cast<
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const gridding_window&,
			weight_precision,
			const execution_context&,
			array*
		>(&match_slices_likelihood),
		nb::arg("log_prior"), nb::arg("images"), nb::arg("volumes"),
		nb::arg("transforms"), nb::arg("shifts"), nb::arg("radial_weights"),
		nb::arg("window"), nb::arg("weight_precision"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"match_weighted_slices_likelihood",
		nb::overload_cast<
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const gridding_window&,
			weight_precision,
			const execution_context&,
			array*
		>(&match_weighted_slices_likelihood),
		nb::arg("log_prior"), nb::arg("images"), nb::arg("volumes"),
		nb::arg("transforms"), nb::arg("shifts"), nb::arg("spectrum_weights"),
		nb::arg("radial_weights"),
		nb::arg("window"), nb::arg("weight_precision"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"match_ctf_slices_likelihood",
		nb::overload_cast<
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const gridding_window&,
			const ctf_optics&,
			double,
			weight_precision,
			const execution_context&,
			array*
		>(&match_ctf_slices_likelihood),
		nb::arg("log_prior"), nb::arg("images"), nb::arg("volumes"),
		nb::arg("transforms"), nb::arg("shifts"), nb::arg("ctf"),
		nb::arg("radial_weights"),
		nb::arg("window"), nb::arg("optics"), nb::arg("pixel_size"),
		nb::arg("weight_precision"),
		nb::arg("context"),
		nb::arg("out").none() = nb::none()
	);
	m.def(
		"correlate_slices",
		nb::overload_cast<
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const gridding_window&,
			weight_precision,
			const execution_context&,
			array*,
			array*
		>(&correlate_slices),
		nb::arg("cross"), nb::arg("power"), nb::arg("images"),
		nb::arg("volumes"), nb::arg("transforms"), nb::arg("shifts"),
		nb::arg("weights"), nb::arg("radial_weights"),
		nb::arg("window"), nb::arg("weight_precision"),
		nb::arg("context"),
		nb::arg("cross_out").none() = nb::none(),
		nb::arg("power_out").none() = nb::none()
	);
	m.def(
		"correlate_weighted_slices",
		nb::overload_cast<
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const gridding_window&,
			weight_precision,
			const execution_context&,
			array*,
			array*
		>(&correlate_weighted_slices),
		nb::arg("cross"), nb::arg("power"), nb::arg("images"),
		nb::arg("volumes"), nb::arg("transforms"), nb::arg("shifts"),
		nb::arg("spectrum_weights"), nb::arg("weights"),
		nb::arg("radial_weights"),
		nb::arg("window"), nb::arg("weight_precision"),
		nb::arg("context"),
		nb::arg("cross_out").none() = nb::none(),
		nb::arg("power_out").none() = nb::none()
	);
	m.def(
		"correlate_ctf_slices",
		nb::overload_cast<
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const_array_ref,
			const gridding_window&,
			const ctf_optics&,
			double,
			weight_precision,
			const execution_context&,
			array*,
			array*
		>(&correlate_ctf_slices),
		nb::arg("cross"), nb::arg("power"),
		nb::arg("images"), nb::arg("volumes"), nb::arg("transforms"),
		nb::arg("shifts"), nb::arg("ctf"), nb::arg("weights"),
		nb::arg("radial_weights"),
		nb::arg("window"), nb::arg("optics"), nb::arg("pixel_size"),
		nb::arg("weight_precision"),
		nb::arg("context"),
		nb::arg("cross_out").none() = nb::none(),
		nb::arg("power_out").none() = nb::none()
	);
}

} // namespace em
} // namespace rexlib
