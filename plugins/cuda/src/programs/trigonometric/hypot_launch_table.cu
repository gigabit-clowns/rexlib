// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/trigonometric/hypot_functor.hpp>
#include <rexlib/ops/trigonometric/hypot_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::hypot_operation,
	rexlib::portable::hypot_functor
>;
