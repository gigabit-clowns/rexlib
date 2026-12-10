// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/trigonometric/radians_functor.hpp>
#include <rexlib/ops/trigonometric/radians_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::radians_operation,
	rexlib::portable::radians_functor
>;
