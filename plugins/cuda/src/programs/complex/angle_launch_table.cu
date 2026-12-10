// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/complex/angle_functor.hpp>
#include <rexlib/ops/complex/angle_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::angle_operation,
	rexlib::portable::angle_functor
>;
