// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/compare/not_equal_functor.hpp>
#include <rexlib/ops/compare/not_equal_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::not_equal_operation,
	rexlib::portable::not_equal_functor
>;
