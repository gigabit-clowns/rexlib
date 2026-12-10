// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/logical/is_nan_functor.hpp>
#include <rexlib/ops/logical/is_nan_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::is_nan_operation,
	rexlib::portable::is_nan_functor
>;
