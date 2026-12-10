// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/selection/maximum_functor.hpp>
#include <rexlib/ops/selection/maximum_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::maximum_operation,
	rexlib::portable::maximum_functor
>;
