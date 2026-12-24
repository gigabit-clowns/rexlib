// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../differential/tolerance.hpp"

#include <rexlib/backends/portable/em/parameters/ctf_optics/ctf_phase_coefficients.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>

#include <array>
#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The distance a CTF of one image may lie from its value on the
 * other backend, at each frequency, as @ref measure_ctf_distances works it
 * out.
 */
class ctf_distance
{
public:
	/**
	 * @brief Derive what the distance depends on from the parameters of an
	 * image.
	 *
	 * @param type The element type, float32 or float64.
	 * @param coefficients The coefficients of the optics and the sampling.
	 * @param rank The rank of the CTF: 1 or 2.
	 * @param values The parameters of the image, as doubles: the defocus
	 * and the phase shift in one dimension; the two defoci, the angle and
	 * the phase shift in two.
	 * @throws std::invalid_argument If the type is not float32 or float64.
	 */
	ctf_distance(
		numerical_type type,
		const portable::ctf_phase_coefficients &coefficients,
		std::size_t rank,
		const std::array<double, 4> &values
	);

	/**
	 * @brief Get the distance at a frequency.
	 *
	 * @param k_x The frequency along x, in samples.
	 * @param k_y The frequency along y, in samples: 0 in one dimension.
	 * @return double The distance; infinite where the phase may not be
	 * finite.
	 */
	double operator()(double k_x, double k_y) const noexcept;

private:
	/// The relative error of a phase on one side, gamma(c).
	double m_gamma;
	/// The machine epsilon of the type.
	double m_epsilon;
	/// The greatest finite value of the type.
	double m_maximum;
	/// The coefficient of s.
	double m_defocus;
	/// The coefficient of s^2.
	double m_aberration;
	/// The constant term of the phase.
	double m_phase;
	/// The coefficient of k_x^2 - k_y^2.
	double m_axial;
	/// The coefficient of k_x k_y.
	double m_diagonal;
};

/**
 * @brief Measure the distance each element of a CTF may lie from its value
 * on the other backend.
 *
 * Both backends evaluate sin(φ(k)) in the element type T, with
 * φ = d·s − a·s² + p + x·(k_x² − k_y²) + y·k_x·k_y and s = k_x² + k_y², from
 * coefficients d, a, p, x and y derived from the parameters in double
 * precision (x and y in two dimensions only). The frequencies, their
 * squares, their products, s and k_x² − k_y² are whole numbers below 2^24,
 * which T holds. Each side therefore rounds a term at most `c` times, the
 * product s·s, the product by its coefficient and each of the sums after
 * it, whether or not nvcc or the host compiler fuses them: c = 4 in one
 * dimension and 6 in two. Each side lies within γ(c) of the sum of the
 * moduli of the terms, and the two within 2·γ(c), with γ(c) =
 * c·u / (1 − c·u) and u the unit roundoff of T.
 *
 * In two dimensions x and y are cast to T from the double cosine and sine
 * of the angle, which the device and the host may round apart, so either
 * may differ by one unit in the last place of T: ε_T·(|x·(k_x² − k_y²)| +
 * |y·k_x·k_y|) more.
 *
 * The sine passes the error of its argument on, at most unchanged, and adds
 * its own: it is within two units in the last place of the correctly rounded
 * value on the device, as the CUDA programming guide documents for sinf and
 * sin, and within three on the host, as Highway states. Rounding adds half a
 * unit on each side, and a unit is ε_T / 2 at most for a value of modulus
 * below 1. The distance is therefore that of the phase plus 3·ε_T.
 *
 * The distance is infinite where a term or its sum is not finite or may
 * overflow T, since the order the terms are summed in then decides whether
 * the phase is finite.
 *
 * @param type The element type, float32 or float64.
 * @param parameters The parameters on the host, with the parameters of an
 * element along the last axis: the defocus and the phase shift in one
 * dimension; the two defoci, the angle and the phase shift in two.
 * @param rank The rank of the core of the output: 1 or 2.
 * @param extent The number of samples n along each axis of an image.
 * @param optics The optics.
 * @param pixel_size The size of a pixel, in angstroms.
 * @return std::vector<double> The distance of each element of the output,
 * in row-major order: the batch elements of @p parameters, then the
 * frequencies k ≤ n / 2, along rows of n frequencies in two dimensions,
 * the negative ones last.
 * @throws std::invalid_argument If the type is not float32 or float64, the
 * rank is not 1 or 2, or the last axis does not hold the parameters of
 * the rank.
 */
std::vector<double> measure_ctf_distances(
	numerical_type type,
	const_array_ref parameters,
	std::size_t rank,
	std::size_t extent,
	const em::ctf_optics &optics,
	double pixel_size
);

/**
 * @brief Make the tolerance of a CTF.
 *
 * @param type The element type.
 * @param rank The rank of the core of the output: 1 or 2.
 * @param extent The number of samples along each axis of an image.
 * @param optics The optics.
 * @param pixel_size The size of a pixel, in angstroms.
 * @return tolerance The distance of each element, as
 * @ref measure_ctf_distances gives it from the parameters.
 */
tolerance make_ctf_tolerance(
	numerical_type type,
	std::size_t rank,
	std::size_t extent,
	const em::ctf_optics &optics,
	double pixel_size
);

} // namespace cuda
} // namespace rexlib
