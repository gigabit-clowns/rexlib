// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/trigonometric/sin_functor.hpp>
#include <rexlib/ops/trigonometric/sin_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::sin_operation,
	rexlib::portable::sin_functor
>;
