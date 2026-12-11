// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/reduction/reducer_reduction_launch.hpp"

#include <rexlib/backends/portable/programs/reduction/count_nonzero_reducer.hpp>
#include <rexlib/ops/reduction/count_nonzero_operation.hpp>

template struct rexlib::cuda::reducer_reduction_launchers<
	rexlib::ops::count_nonzero_operation,
	rexlib::portable::count_nonzero_reducer
>;
