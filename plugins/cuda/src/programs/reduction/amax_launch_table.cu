// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/reduction/reducer_reduction_launch.hpp"

#include <rexlib/backends/portable/programs/reduction/amax_reducer.hpp>
#include <rexlib/ops/reduction/amax_operation.hpp>

template struct rexlib::cuda::reducer_reduction_launchers<
	rexlib::ops::amax_operation,
	rexlib::portable::amax_reducer
>;
