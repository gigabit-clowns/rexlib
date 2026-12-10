// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/arithmetic/divide_functor.hpp>
#include <rexlib/ops/arithmetic/divide_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::divide_operation,
	rexlib::portable::divide_functor
>;
