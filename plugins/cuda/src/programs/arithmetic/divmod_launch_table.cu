// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/arithmetic/divmod_functor.hpp>
#include <rexlib/ops/arithmetic/divmod_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::divmod_operation,
	rexlib::portable::divmod_functor
>;
