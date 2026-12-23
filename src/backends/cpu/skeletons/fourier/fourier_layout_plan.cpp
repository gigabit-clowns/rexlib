// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/skeletons/fourier/fourier_layout_plan.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/platform/assert.hpp>

#include <utility>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief Restate a stride in the unit pocketfft measures them in.
 *
 * A layout counts in elements and pocketfft counts in bytes, which is what
 * lets it transform an operand whose elements are interleaved with something
 * else. The element type is known once the program is built, so the
 * conversion happens here and never again.
 */
std::vector<std::ptrdiff_t> to_byte_strides(
	const std::vector<std::ptrdiff_t> &strides,
	std::size_t element_size
)
{
	std::vector<std::ptrdiff_t> result;
	result.reserve(strides.size());
	for (const auto stride : strides)
	{
		result.push_back(stride * static_cast<std::ptrdiff_t>(element_size));
	}
	return result;
}

/**
 * @brief Assert that a half spectrum is that of a signal: n / 2 + 1
 * coefficients along the halved axis, and every other axis whole.
 */
void assert_half_spectrum(
	const std::vector<std::size_t> &signal_extents,
	const std::vector<std::size_t> &spectrum_extents,
	std::size_t halved_axis
)
{
	REXLIB_ASSERT(spectrum_extents.size() == signal_extents.size());
	for (std::size_t i = 0; i < spectrum_extents.size(); ++i)
	{
		const auto expected = (i == halved_axis)
			? (signal_extents[i] / 2) + 1
			: signal_extents[i];
		(void) expected;
		REXLIB_ASSERT(spectrum_extents[i] == expected);
	}
}

/**
 * @brief Count the samples reaching each transformed value.
 */
std::size_t count_samples(
	const std::vector<std::size_t> &shape,
	span<const std::size_t> axes
)
{
	std::size_t result = 1;
	for (const auto axis : axes)
	{
		REXLIB_ASSERT(axis < shape.size());
		REXLIB_ASSERT(shape[axis] > 0);
		result *= shape[axis];
	}
	return result;
}

} // anonymous namespace

fourier_layout_plan::fourier_layout_plan(
	const operand_descriptor &output_descriptor,
	const operand_descriptor &input_descriptor,
	span<const std::size_t> axes,
	fourier_transform_kind kind
)
	: m_axes(axes.begin(), axes.end())
	, m_input_offset(input_descriptor.get_layout().get_offset())
	, m_output_offset(output_descriptor.get_layout().get_offset())
	, m_sample_count(1)
{
	const auto &output_layout = output_descriptor.get_layout();
	const auto &input_layout = input_descriptor.get_layout();

	std::vector<std::size_t> output_extents;
	std::vector<std::size_t> input_extents;
	std::vector<std::ptrdiff_t> output_strides;
	std::vector<std::ptrdiff_t> input_strides;
	output_layout.get_extents(output_extents);
	input_layout.get_extents(input_extents);
	output_layout.get_strides(output_strides);
	input_layout.get_strides(input_strides);

	switch (kind)
	{
	case fourier_transform_kind::complex_to_complex:
		REXLIB_ASSERT(output_extents == input_extents);
		m_shape = std::move(input_extents);
		break;

	case fourier_transform_kind::real_to_complex:
		REXLIB_ASSERT(!axes.empty());
		assert_half_spectrum(input_extents, output_extents, axes.back());
		m_shape = std::move(input_extents);
		break;

	case fourier_transform_kind::complex_to_real:
		REXLIB_ASSERT(!axes.empty());
		assert_half_spectrum(output_extents, input_extents, axes.back());
		m_shape = std::move(output_extents);
		break;
	}

	m_input_strides = to_byte_strides(
		input_strides,
		get_size(input_descriptor.get_data_type())
	);
	m_output_strides = to_byte_strides(
		output_strides,
		get_size(output_descriptor.get_data_type())
	);
	m_sample_count = count_samples(m_shape, axes);

	// The two operands only pair up element by element when they share their
	// extents, which is the one kind that ever needs them paired.
	if (kind == fourier_transform_kind::complex_to_complex)
	{
		joint_layout_builder builder;
		builder.set_extents(make_span(m_shape));
		builder.add_operand(
			make_span(m_shape),
			make_span(output_strides),
			0
		);
		builder.add_operand(
			make_span(m_shape),
			make_span(input_strides),
			0
		);
		m_conversion_layout = builder.build();
	}
}

const std::vector<std::size_t>&
fourier_layout_plan::get_shape() const noexcept
{
	return m_shape;
}

const std::vector<std::size_t>&
fourier_layout_plan::get_axes() const noexcept
{
	return m_axes;
}

const std::vector<std::ptrdiff_t>&
fourier_layout_plan::get_input_strides() const noexcept
{
	return m_input_strides;
}

const std::vector<std::ptrdiff_t>&
fourier_layout_plan::get_output_strides() const noexcept
{
	return m_output_strides;
}

std::ptrdiff_t fourier_layout_plan::get_input_offset() const noexcept
{
	return m_input_offset;
}

std::ptrdiff_t fourier_layout_plan::get_output_offset() const noexcept
{
	return m_output_offset;
}

std::size_t fourier_layout_plan::get_sample_count() const noexcept
{
	return m_sample_count;
}

const joint_layout&
fourier_layout_plan::get_conversion_layout() const noexcept
{
	return m_conversion_layout;
}

} // namespace cpu
} // namespace rexlib
