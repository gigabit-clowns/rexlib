// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/trigonometric/sincos_functor.hpp>
#include <rexlib/ops/trigonometric/sincos_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::sincos_operation,
	rexlib::portable::sincos_functor
>;
