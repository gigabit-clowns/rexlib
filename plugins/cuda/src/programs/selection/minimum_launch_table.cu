// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/selection/minimum_functor.hpp>
#include <rexlib/ops/selection/minimum_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::minimum_operation,
	rexlib::portable::minimum_functor
>;
