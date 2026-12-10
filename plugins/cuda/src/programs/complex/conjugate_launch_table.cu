// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/complex/conjugate_functor.hpp>
#include <rexlib/ops/complex/conjugate_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::conjugate_operation,
	rexlib::portable::conjugate_functor
>;
