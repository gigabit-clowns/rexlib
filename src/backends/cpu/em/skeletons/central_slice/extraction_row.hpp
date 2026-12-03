// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/slice_frame.hpp>

#include <complex>
#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief A row of a slice to extract: the samples of one frequency along y.
 *
 * The sample of the frequency k_x along x reads the volume at
 * base + k_x step, and is written at k_x times the sample stride from the
 * first sample of the row.
 *
 * @tparam T The real type of the slice.
 */
template <typename T>
class extraction_row
{
public:
	using complex_type = std::complex<T>;

	/**
	 * @brief Construct a row.
	 *
	 * @param k_y The frequency of the row along y.
	 * @param base The frequency of the volume the sample k_x = 0 reads.
	 * @param step The step of that frequency per unit of k_x.
	 * @param samples The sample k_x = 0 of the row.
	 * @param sample_stride The distance between two samples, in elements.
	 * @param x_phases The phase factor of each frequency along x.
	 * @param y_phase The phase factor of the row.
	 * @param radial_weights The weight of the shell 0.
	 * @param radial_stride The distance between the weights of two shells,
	 * in elements.
	 * @param last_shell The last shell that takes its weight.
	 */
	extraction_row(
		std::ptrdiff_t k_y,
		const volume_frequency &base,
		const volume_frequency &step,
		complex_type *samples,
		std::ptrdiff_t sample_stride,
		const complex_type *x_phases,
		const complex_type &y_phase,
		const T *radial_weights,
		std::ptrdiff_t radial_stride,
		std::ptrdiff_t last_shell
	) noexcept;

	std::ptrdiff_t get_k_y() const noexcept;
	const volume_frequency& get_base() const noexcept;
	const volume_frequency& get_step() const noexcept;
	complex_type* get_samples() const noexcept;
	std::ptrdiff_t get_sample_stride() const noexcept;
	const complex_type* get_x_phases() const noexcept;
	complex_type get_y_phase() const noexcept;
	const T* get_radial_weights() const noexcept;
	std::ptrdiff_t get_radial_stride() const noexcept;
	std::ptrdiff_t get_last_shell() const noexcept;

private:
	std::ptrdiff_t m_k_y;
	volume_frequency m_base;
	volume_frequency m_step;
	complex_type *m_samples;
	std::ptrdiff_t m_sample_stride;
	const complex_type *m_x_phases;
	complex_type m_y_phase;
	const T *m_radial_weights;
	std::ptrdiff_t m_radial_stride;
	std::ptrdiff_t m_last_shell;
};

} // namespace cpu
} // namespace rexlib

#include "extraction_row.inl"
