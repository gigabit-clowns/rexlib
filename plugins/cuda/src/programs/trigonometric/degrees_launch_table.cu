// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/trigonometric/degrees_functor.hpp>
#include <rexlib/ops/trigonometric/degrees_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::degrees_operation,
	rexlib::portable::degrees_functor
>;
