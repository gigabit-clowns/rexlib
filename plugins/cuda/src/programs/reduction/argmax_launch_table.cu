// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/reduction/reducer_reduction_launch.hpp"

#include <rexlib/backends/portable/programs/reduction/argmax_reducer.hpp>
#include <rexlib/ops/reduction/argmax_operation.hpp>

template struct rexlib::cuda::reducer_reduction_launchers<
	rexlib::ops::argmax_operation,
	rexlib::portable::argmax_reducer,
	rexlib::cuda::linear_index_tag
>;
