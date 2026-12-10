// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/selection/where_functor.hpp>
#include <rexlib/ops/selection/where_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::where_operation,
	rexlib::portable::where_functor
>;
