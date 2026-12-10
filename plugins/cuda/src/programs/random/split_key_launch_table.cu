// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/random/fold_in_key_functor.hpp>
#include <rexlib/ops/random/split_key_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::split_key_operation,
	rexlib::portable::fold_in_key_functor,
	rexlib::cuda::core_index_tag
>;
