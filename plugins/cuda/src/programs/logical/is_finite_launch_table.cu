// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/logical/is_finite_functor.hpp>
#include <rexlib/ops/logical/is_finite_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::is_finite_operation,
	rexlib::portable::is_finite_functor
>;
