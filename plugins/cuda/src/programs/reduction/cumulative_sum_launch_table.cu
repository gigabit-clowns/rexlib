// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/scan/reducer_scan_launch.hpp"

#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/ops/reduction/cumulative_sum_operation.hpp>

template struct rexlib::cuda::reducer_scan_launchers<
	rexlib::ops::cumulative_sum_operation,
	rexlib::portable::sum_reducer
>;
