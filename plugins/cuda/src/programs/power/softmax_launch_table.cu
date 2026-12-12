// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/reduce_map/reducer_map_launch.hpp"

#include <rexlib/backends/portable/programs/power/softmax_map_functor.hpp>
#include <rexlib/backends/portable/programs/power/softmax_statistics_reducer.hpp> // editorconfig-checker-disable-line
#include <rexlib/ops/power/softmax_operation.hpp>

template struct rexlib::cuda::reducer_map_launchers<
	rexlib::ops::softmax_operation,
	rexlib::portable::softmax_statistics_reducer,
	rexlib::portable::softmax_map_functor
>;
