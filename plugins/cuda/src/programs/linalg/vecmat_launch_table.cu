// SPDX-License-Identifier: GPL-3.0-only

#include "matrix_product_support.hpp"

#include "../../skeletons/reduction/reducer_reduction_launch.hpp"

#include <rexlib/backends/portable/programs/reduction/vecdot_reducer.hpp>
#include <rexlib/ops/linalg/vecmat_operation.hpp>

template struct rexlib::cuda::reducer_reduction_launchers<
	rexlib::ops::vecmat_operation,
	rexlib::portable::vecdot_reducer,
	rexlib::cuda::no_index_tag,
	rexlib::cuda::matrix_product_support
>;
