// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/top_selection/order_top_selection_launch.hpp"

#include <rexlib/backends/portable/programs/sorting/larger_first.hpp>
#include <rexlib/ops/sorting/top_k_operation.hpp>

template struct rexlib::cuda::order_top_selection_launchers<
	rexlib::ops::top_k_operation,
	rexlib::portable::larger_first
>;
