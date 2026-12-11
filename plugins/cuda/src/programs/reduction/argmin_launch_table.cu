// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/reduction/reducer_reduction_launch.hpp"

#include <rexlib/backends/portable/programs/reduction/argmin_reducer.hpp>
#include <rexlib/ops/reduction/argmin_operation.hpp>

template struct rexlib::cuda::reducer_reduction_launchers<
	rexlib::ops::argmin_operation,
	rexlib::portable::argmin_reducer,
	rexlib::cuda::linear_index_tag
>;
