// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/functional/alignment.hpp>

#include <rexlib/core/dispatch/execute.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/alignment/correlate_ctf_slices_operation.hpp>
#include <rexlib/em/ops/alignment/match_ctf_slices_likelihood_operation.hpp>

#include <array>
#include <utility>

namespace rexlib
{
namespace em
{

array match_ctf_slices_likelihood(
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
	return match_ctf_slices_likelihood(
		log_prior,
		images,
		volumes,
		transforms,
		shifts,
		ctf,
		radial_weights,
		window,
		optics,
		pixel_size,
		weight_precision::exact,
		context,
		out
	);
}

array match_ctf_slices_likelihood(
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
	weight_precision precision,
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
		match_ctf_slices_likelihood_operation(
			window, optics, pixel_size, precision
		),
		make_span(inputs),
		context,
		out
	);
}

std::pair<array, array> correlate_ctf_slices(
	const_array_ref cross,
	const_array_ref power,
	const_array_ref images,
	const_array_ref volumes,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref ctf,
	const_array_ref weights,
	const_array_ref radial_weights,
	const gridding_window &window,
	const ctf_optics &optics,
	double pixel_size,
	const execution_context &context,
	array *cross_out,
	array *power_out
)
{
	return correlate_ctf_slices(
		cross,
		power,
		images,
		volumes,
		transforms,
		shifts,
		ctf,
		weights,
		radial_weights,
		window,
		optics,
		pixel_size,
		weight_precision::exact,
		context,
		cross_out,
		power_out
	);
}

std::pair<array, array> correlate_ctf_slices(
	const_array_ref cross,
	const_array_ref power,
	const_array_ref images,
	const_array_ref volumes,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref ctf,
	const_array_ref weights,
	const_array_ref radial_weights,
	const gridding_window &window,
	const ctf_optics &optics,
	double pixel_size,
	weight_precision precision,
	const execution_context &context,
	array *cross_out,
	array *power_out
)
{
	std::array<array, 2> outputs;
	if (cross_out)
	{
		outputs[0] = cross_out->share();
	}
	if (power_out)
	{
		outputs[1] = power_out->share();
	}

	const std::array<const_array_ref, 9> inputs = {
		cross,
		power,
		images,
		volumes,
		transforms,
		shifts,
		ctf,
		weights,
		radial_weights
	};
	execute(
		correlate_ctf_slices_operation(window, optics, pixel_size, precision),
		make_span(outputs),
		make_span(inputs),
		context
	);

	return std::make_pair(std::move(outputs[0]), std::move(outputs[1]));
}

} // namespace em
} // namespace rexlib
