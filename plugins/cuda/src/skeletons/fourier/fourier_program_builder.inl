// SPDX-License-Identifier: GPL-3.0-only

#include "fourier_program_builder.hpp"

#include "fourier_program.hpp"
#include "fourier_scale_launch_table.hpp"
#include "fourier_transform_kind.hpp"

#include "../../hardware/cuda_command_queue.hpp"
#include "../../programs/assignment/copy/copy_launch_table.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_accessors.hpp>
#include <rexlib/ops/fourier/fourier_normalization.hpp>

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

template <typename Op, typename Transform>
inline
backend_priority fourier_program_builder<Op, Transform>::get_suitability(
	const operation &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	command_queue &queue
) const
{
	const auto result = base_type::get_suitability(
		operation,
		output_descriptors,
		input_descriptors,
		queue
	);
	if (result == backend_priority::unsupported)
	{
		return result;
	}

	// The base checked that the operation is Op.
	using accessors_type =
		shape_rule_accessors<typename Op::shape_rule_type>;
	const auto axes = accessors_type::get_named_axes(
		static_cast<const Op&>(operation).get_parameters()
	);
	if (axes.size() > fourier_transform_geometry::max_rank)
	{
		return backend_priority::unsupported;
	}
	return result;
}

template <typename Op, typename Transform>
inline
fourier_plan fourier_program_builder<Op, Transform>::make_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	using accessors_type =
		shape_rule_accessors<typename Op::shape_rule_type>;
	const auto &output = output_descriptors[0];
	const auto &input = input_descriptors[0];
	return fourier_plan(
		output.get_layout(),
		input.get_layout(),
		accessors_type::get_named_axes(operation.get_parameters()),
		get_size(output.get_data_type()),
		get_size(input.get_data_type()),
		Transform::get_kind()
	);
}

template <typename Op, typename Transform>
template <typename Out, typename In>
inline
std::shared_ptr<program> fourier_program_builder<Op, Transform>::make_program(
	const Op &operation,
	fourier_plan &plan,
	type_list<Out> /*output_element_types*/,
	type_list<In> /*input_element_types*/,
	command_queue &queue,
	program_cache *cache
) const
{
	using fft_type = typename Transform::fft_type;

	constexpr auto output_type = numerical_type_of<Out>::value;
	constexpr auto input_type = numerical_type_of<In>::value;
	constexpr auto kind = Transform::get_kind();
	// The input is staged as the output's type for a complex transform,
	// and as itself for a real one; the complex operand is scaled.
	const auto output_index = static_cast<std::size_t>(output_type);
	const auto input_index = static_cast<std::size_t>(input_type);
	const auto staged_index =
		kind == fourier_transform_kind::complex_to_complex
			? output_index
			: input_index;
	const auto complex_type = kind == fourier_transform_kind::complex_to_real
		? input_type
		: output_type;
	const auto complex_index = static_cast<std::size_t>(complex_type);
	const auto copy_in = copy_launchers[staged_index][input_index];
	const auto copy = copy_launchers[output_index][output_index];
	const auto scale_launcher = fourier_scale_launchers[complex_index];
	if (copy_in == nullptr || copy == nullptr || scale_launcher == nullptr)
	{
		throw std::logic_error(
			"fourier_program_builder: No copy or scaling for the element "
			"types of the operands."
		);
	}

	std::optional<fft_type> fft;
	if (const auto *const geometry = plan.get_geometry())
	{
		fft.emplace(
			*geometry,
			complex_type,
			cuda_command_queue::cast(queue).get_ordinal(),
			cache
		);
	}

	const auto scale = ops::get_fourier_scale(
		operation.get_normalization(),
		Transform::get_direction(),
		plan.get_sample_count()
	);
	return std::make_shared<fourier_program<fft_type>>(
		std::move(plan),
		std::move(fft),
		Transform::get_direction(),
		scale,
		copy_in,
		copy,
		scale_launcher
	);
}

} // namespace cuda
} // namespace rexlib
