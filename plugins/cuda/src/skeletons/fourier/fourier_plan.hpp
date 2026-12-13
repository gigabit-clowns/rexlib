// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "fourier_transform_geometry.hpp"

#include "../../loops/kernel_layout.hpp"

#include <rexlib/core/span.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace rexlib
{

class strided_layout;

namespace cuda
{

/**
 * @brief A buffer a transform reads or writes.
 */
enum class fourier_buffer
{
	/// The input operand.
	input,
	/// The output operand.
	output,
	/// The staging buffer, the program's second scratch buffer.
	scratch
};

/**
 * @brief How a program transforms one operand into another along up to
 * @ref fourier_transform_geometry::max_rank of their axes, settled at build
 * time.
 *
 * The transform is a batch in the advanced layout of an FFT library. An
 * operand whose elements that layout can describe is transformed where it
 * is: in the order of the output's strides, the strides of its transformed
 * axes nest, each a positive multiple of the next that holds the axis
 * within it, and its batch axes coalesce. One batch axis, the coalesced
 * group of most elements with positive strides, is the library's batch; the
 * others are walked by the host, one transform per position.
 *
 * A real transform, to or from a half spectrum, halves the last axis named.
 * That axis is the innermost of the library's layout, after the others,
 * whatever the strides; an operand is described when its strides nest in
 * that order, the half spectrum's counted in its own extents, and the
 * signal when each launch starts it on a whole complex element: its offset
 * and its strides along the batch axes the host walks are even.
 *
 * Any other operand is staged. For a complex transform the input is copied
 * into the output when the output is described, and transformed there in
 * place, as is a real input to it, and otherwise into a dense staging
 * buffer, which then holds the output until a last pass copies it over. A
 * staging buffer holds the transformed axes innermost, in the plan's order,
 * and the batch axes outside them.
 *
 * A real transform stages through that buffer alone, dense in elements of
 * the half spectrum. Seen as real, the halved axis keeps its stride and
 * every other doubles: each line of the half spectrum holds its signal's
 * line, padded, and a transform between the two views runs in place. A
 * half spectrum is always staged, and the copy that stages it carries the
 * scale.
 *
 * Transformed axes of extent one are left out: a transform along them is
 * the identity. Without any other, a complex program is a copy that
 * converts the input to the type of the output. The halved axis is kept,
 * whatever its extent.
 *
 * Offsets and strides of kernel layouts are in bytes; those of the geometry
 * in elements.
 */
class fourier_plan
{
public:
	/**
	 * @brief Plan the transform between two operands.
	 *
	 * @param output The layout of the output.
	 * @param input The layout of the input.
	 * @param axes The transformed axes, without repetitions, at most
	 * @ref fourier_transform_geometry::max_rank of them.
	 * @param output_element_size The size of an element of the output.
	 * @param input_element_size The size of an element of the input. A real
	 * input is one smaller than the output's.
	 * @param kind The domain of each operand. The real one of a real
	 * transform is the signal, and the other holds `n / 2 + 1` elements
	 * along the last axis named.
	 *
	 * @throws std::invalid_argument When the operands do not have the
	 * extents @p kind implies, when a real transform names no axis, when a
	 * transformed axis is empty, or when there are more axes than a
	 * transform has.
	 * @throws std::out_of_range When an axis is not within the rank.
	 */
	fourier_plan(
		const strided_layout &output,
		const strided_layout &input,
		span<const std::size_t> axes,
		std::size_t output_element_size,
		std::size_t input_element_size,
		fourier_transform_kind kind
	);

	/**
	 * @brief Get the number of samples that reach each transformed value.
	 *
	 * @return std::size_t The product of the signal's extents along the
	 * named axes: those of the operand that is not a half spectrum.
	 */
	std::size_t get_sample_count() const noexcept;

	/**
	 * @brief Get the batch of transforms of one launch.
	 *
	 * @return const fourier_transform_geometry* The geometry, or nullptr
	 * when there is no transform to run: no transformed axis has more than
	 * one element, and the program is a copy, or the operands have no
	 * element.
	 */
	const fourier_transform_geometry* get_geometry() const noexcept;

	/**
	 * @brief Get the buffer the transform reads.
	 *
	 * @return fourier_buffer The buffer.
	 */
	fourier_buffer get_transform_source() const noexcept;

	/**
	 * @brief Get the buffer the transform writes.
	 *
	 * @return fourier_buffer The buffer.
	 */
	fourier_buffer get_transform_destination() const noexcept;

	/**
	 * @brief Get the number of batches the host walks.
	 *
	 * @return std::size_t The number of transform launches. Zero without a
	 * transform.
	 */
	std::size_t get_launch_count() const noexcept;

	/**
	 * @brief Get where the transform reads in one launch.
	 *
	 * @param launch The launch, below @ref get_launch_count.
	 * @return std::int64_t Bytes from the start of the source's buffer.
	 */
	std::int64_t get_source_offset(std::size_t launch) const noexcept;

	/**
	 * @brief Get where the transform writes in one launch.
	 *
	 * @param launch The launch, below @ref get_launch_count.
	 * @return std::int64_t Bytes from the start of the destination's
	 * buffer.
	 */
	std::int64_t get_destination_offset(std::size_t launch) const noexcept;

	/**
	 * @brief Get the copy of the input before the transform, the destination
	 * first.
	 *
	 * @return const kernel_layout* The layout, or nullptr unless the input
	 * is staged or the program is a copy.
	 */
	const kernel_layout* get_copy_in() const noexcept;

	/**
	 * @brief Tell whether the copy of the input carries the scale.
	 *
	 * @return bool True for a half spectrum, which is always copied before
	 * its transform; the scale is then left out of the last pass. False
	 * otherwise: the last pass scales.
	 */
	bool is_copy_in_scaled() const noexcept;

	/**
	 * @brief Get the buffer the input is copied into.
	 *
	 * @return fourier_buffer The output or the staging buffer.
	 */
	fourier_buffer get_copy_in_destination() const noexcept;

	/**
	 * @brief Get the copy of the staging buffer into the output after the
	 * transform, the output first.
	 *
	 * @return const kernel_layout* The layout, or nullptr unless the output
	 * is staged.
	 */
	const kernel_layout* get_copy_out() const noexcept;

	/**
	 * @brief Get the output paired with itself, for a pass over it in place.
	 *
	 * @return const kernel_layout& The layout.
	 */
	const kernel_layout& get_output_layout() const noexcept;

	/**
	 * @brief Get the size of the staging buffer.
	 *
	 * @return std::size_t Bytes, zero when nothing is staged there.
	 */
	std::size_t get_scratch_size() const noexcept;

private:
	std::size_t m_sample_count;
	std::optional<fourier_transform_geometry> m_geometry;
	fourier_buffer m_source;
	fourier_buffer m_destination;
	std::size_t m_launch_count;
	std::int64_t m_source_offset;
	std::int64_t m_destination_offset;
	/// Extents of the batch axes the host walks, innermost first.
	std::vector<std::size_t> m_host_extents;
	/// Strides in bytes of the source along them.
	std::vector<std::int64_t> m_host_source_strides;
	/// Strides in bytes of the destination along them.
	std::vector<std::int64_t> m_host_destination_strides;
	std::optional<kernel_layout> m_copy_in;
	fourier_buffer m_copy_in_destination;
	bool m_is_copy_in_scaled;
	std::optional<kernel_layout> m_copy_out;
	std::optional<kernel_layout> m_output_layout;
	std::size_t m_scratch_size;
};

} // namespace cuda
} // namespace rexlib
