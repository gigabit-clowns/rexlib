// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/reduction/reducer_reduction_launch.hpp"

#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/ops/reduction/sum_operation.hpp>

template struct rexlib::cuda::reducer_reduction_launchers<
	rexlib::ops::sum_operation,
	rexlib::portable::sum_reducer
>;
