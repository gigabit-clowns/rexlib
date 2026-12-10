// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/trigonometric/acos_functor.hpp>
#include <rexlib/ops/trigonometric/acos_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::acos_operation,
	rexlib::portable::acos_functor
>;
