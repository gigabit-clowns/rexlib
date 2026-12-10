// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/trigonometric/asin_functor.hpp>
#include <rexlib/ops/trigonometric/asin_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::asin_operation,
	rexlib::portable::asin_functor
>;
