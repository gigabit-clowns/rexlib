// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/compare/greater_functor.hpp>
#include <rexlib/ops/compare/greater_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::greater_operation,
	rexlib::portable::greater_functor
>;
