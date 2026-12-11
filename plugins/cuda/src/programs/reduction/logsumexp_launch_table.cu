// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/reduction/reducer_reduction_launch.hpp"

#include <rexlib/backends/portable/programs/reduction/logsumexp_reducer.hpp>
#include <rexlib/ops/reduction/logsumexp_operation.hpp>

template struct rexlib::cuda::reducer_reduction_launchers<
	rexlib::ops::logsumexp_operation,
	rexlib::portable::logsumexp_reducer
>;
