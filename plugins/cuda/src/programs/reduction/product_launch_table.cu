// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/reduction/reducer_reduction_launch.hpp"

#include <rexlib/backends/portable/programs/reduction/product_reducer.hpp>
#include <rexlib/ops/reduction/product_operation.hpp>

template struct rexlib::cuda::reducer_reduction_launchers<
	rexlib::ops::product_operation,
	rexlib::portable::product_reducer
>;
