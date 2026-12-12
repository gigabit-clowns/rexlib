// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/reduction/reducer_reduction_launch.hpp"

#include <rexlib/backends/portable/programs/reduction/vecdot_reducer.hpp>
#include <rexlib/ops/linalg/vecdot_operation.hpp>

template struct rexlib::cuda::reducer_reduction_launchers<
	rexlib::ops::vecdot_operation,
	rexlib::portable::vecdot_reducer
>;
