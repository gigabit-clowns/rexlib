// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/functional/alignment.hpp>

#include <rexlib/core/dispatch/execute.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/alignment/match_ctf_slices_operation.hpp>

#include <array>

namespace rexlib
{
namespace em
{

array match_ctf_slices(
	const_array_ref log_prior,
	const_array_ref images,
	const_array_ref volumes,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref ctf,
	const_array_ref radial_weights,
	const gridding_window &window,
	const ctf_optics &optics,
	double pixel_size,
	const execution_context &context,
	array *out
)
{
	const std::array<const_array_ref, 7> inputs = {
		log_prior,
		images,
		volumes,
		transforms,
		shifts,
		ctf,
		radial_weights
	};
	return execute(
		match_ctf_slices_operation(window, optics, pixel_size),
		make_span(inputs),
		context,
		out
	);
}

} // namespace em
} // namespace rexlib
