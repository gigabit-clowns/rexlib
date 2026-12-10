// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/arithmetic/add_functor.hpp>
#include <rexlib/ops/arithmetic/add_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::add_operation,
	rexlib::portable::add_functor
>;
