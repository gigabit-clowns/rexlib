// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/reduction/reducer_reduction_launch.hpp"

#include <rexlib/backends/portable/programs/reduction/any_reducer.hpp>
#include <rexlib/ops/reduction/any_operation.hpp>

template struct rexlib::cuda::reducer_reduction_launchers<
	rexlib::ops::any_operation,
	rexlib::portable::any_reducer
>;
