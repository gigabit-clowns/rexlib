// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/selection/clip_functor.hpp>
#include <rexlib/ops/selection/clip_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::clip_operation,
	rexlib::portable::clip_functor
>;
