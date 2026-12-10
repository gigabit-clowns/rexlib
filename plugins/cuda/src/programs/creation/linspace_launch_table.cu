// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/parametric_functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/creation/linspace_functor.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/ops/creation/linspace_operation.hpp>

#include <cstddef>

template struct rexlib::cuda::parametric_functor_elementwise_launchers<
	rexlib::ops::linspace_operation,
	rexlib::portable::linspace_functor,
	rexlib::cuda::core_index_tag,
	rexlib::scalar_value,
	rexlib::scalar_value,
	std::size_t,
	bool
>;
