// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/parametric_functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/creation/arange_functor.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/ops/creation/arange_operation.hpp>

template struct rexlib::cuda::parametric_functor_elementwise_launchers<
	rexlib::ops::arange_operation,
	rexlib::portable::arange_functor,
	rexlib::cuda::core_index_tag,
	rexlib::scalar_value,
	rexlib::scalar_value
>;
