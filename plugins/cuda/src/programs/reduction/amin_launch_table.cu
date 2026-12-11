// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/reduction/reducer_reduction_launch.hpp"

#include <rexlib/backends/portable/programs/reduction/amin_reducer.hpp>
#include <rexlib/ops/reduction/amin_operation.hpp>

template struct rexlib::cuda::reducer_reduction_launchers<
	rexlib::ops::amin_operation,
	rexlib::portable::amin_reducer
>;
