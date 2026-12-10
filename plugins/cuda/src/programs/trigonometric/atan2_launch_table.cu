// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/trigonometric/atan2_functor.hpp>
#include <rexlib/ops/trigonometric/atan2_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::atan2_operation,
	rexlib::portable::atan2_functor
>;
