// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/rounding/floor_functor.hpp>
#include <rexlib/ops/rounding/floor_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::floor_operation,
	rexlib::portable::floor_functor
>;
