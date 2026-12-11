// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/reduction/reducer_reduction_launch.hpp"

#include <rexlib/backends/portable/programs/reduction/all_reducer.hpp>
#include <rexlib/ops/reduction/all_operation.hpp>

template struct rexlib::cuda::reducer_reduction_launchers<
	rexlib::ops::all_operation,
	rexlib::portable::all_reducer
>;
