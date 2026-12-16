// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP4 spike: the sums of the two contracts as they are written, on the
// host. The coordinates, the weights of the window and the phases of the
// transforms are computed in the type of the case with the library's own
// point forms; the CTF is the one the device evaluated; every sum is in
// double.

#include "spike.hpp"

#include <cmath>
#include <complex>
#include <limits>

namespace spike
{

namespace
{

constexpr double pi = 3.14159265358979323846;

template <typename T, typename Window>
std::complex<double> gather_reference(
	const Window &window,
	int taps,
	const T (&K)[3],
	int extent,
	std::uint64_t seed
)
{
	std::int32_t first[3];
	for (int axis = 0; axis < 3; ++axis)
	{
		first[axis] = window.get_first_voxel(K[axis]);
	}
	std::complex<double> sum(0.0, 0.0);
	for (int tz = 0; tz < taps; ++tz)
	{
		const double z_weight = window.get_weight(first[2], tz, K[2]);
		for (int ty = 0; ty < taps; ++ty)
		{
			const double y_weight = window.get_weight(first[1], ty, K[1]);
			for (int tx = 0; tx < taps; ++tx)
			{
				const double x_weight = window.get_weight(first[0], tx, K[0]);
				double real;
				double imaginary;
				prepared_volume_value(
					extent, first[0] + tx, first[1] + ty, first[2] + tz, seed,
					real, imaginary
				);
				sum += z_weight * y_weight * x_weight
					* std::complex<double>(
						static_cast<double>(static_cast<T>(real)),
						static_cast<double>(static_cast<T>(imaginary))
					);
			}
		}
	}
	return sum;
}

template <typename T>
std::vector<std::complex<double>> make_slices(
	const case_spec &spec,
	const host_inputs &in
)
{
	const auto states = make_slice_states<T>(spec, in);
	const auto taps = get_tap_count(spec.window);
	std::vector<T> table;
	std::int32_t step_count = 0;
	if (spec.window.kind == window_kaiser_bessel)
	{
		const auto values =
			make_kaiser_bessel_table(spec.window.half_width, spec.window.shape);
		table.assign(values.begin(), values.end());
		step_count = static_cast<std::int32_t>(values.size()) - 3;
	}
	const rexlib::portable::kaiser_bessel_window<T> kaiser_bessel(
		table.data(), step_count,
		static_cast<T>(step_count / spec.window.half_width),
		static_cast<T>(spec.window.half_width), taps
	);

	std::vector<std::complex<double>> slices(
		static_cast<std::size_t>(spec.transforms) * in.sample_count
	);
	for (int r = 0; r < spec.transforms; ++r)
	{
		for (int k = 0; k < in.sample_count; ++k)
		{
			const auto point = in.table[k];
			T K[3];
			for (int axis = 0; axis < 3; ++axis)
			{
				const volatile T base = static_cast<T>(
					static_cast<double>(point.ky) * states[r].y_step[axis]
				);
				const volatile T product =
					static_cast<T>(point.kx) * states[r].x_step[axis];
				K[axis] = base + product;
			}
			std::complex<double> value;
			if (spec.window.kind == window_box)
			{
				value = gather_reference(
					rexlib::portable::box_window(), taps, K, spec.extent,
					in.volume_seed
				);
			}
			else if (spec.window.kind == window_linear)
			{
				value = gather_reference(
					rexlib::portable::triangle_window(), taps, K, spec.extent,
					in.volume_seed
				);
			}
			else
			{
				value = gather_reference(
					kaiser_bessel, taps, K, spec.extent, in.volume_seed
				);
			}
			const auto phase = states[r].phase(point.kx, point.ky);
			slices[static_cast<std::size_t>(r) * in.sample_count + k] =
				value * std::complex<double>(phase.re, phase.im);
		}
	}
	return slices;
}

template <typename T>
reference_result compute(
	const case_spec &spec,
	const host_inputs &in,
	const std::vector<double> &device_transfer
)
{
	const int n = spec.n;
	const int columns = n / 2 + 1;
	const int I = spec.images;
	const int R = spec.transforms;
	const int S = spec.shifts;
	const int K = in.sample_count;
	const auto slices = make_slices<T>(spec, in);

	// Per image and sample: m r, c and X.
	std::vector<double> weight(static_cast<std::size_t>(I) * K);
	std::vector<double> ctf(weight.size());
	std::vector<std::complex<double>> image(weight.size());
	for (int i = 0; i < I; ++i)
	{
		for (int k = 0; k < K; ++k)
		{
			const auto point = in.table[k];
			const auto row = point.ky < 0 ? point.ky + n : point.ky;
			const auto at = static_cast<std::size_t>(i) * K + k;
			const auto x = in.images.data()
				+ ((static_cast<std::size_t>(i) * n + row) * columns + point.kx)
				* 2;
			weight[at] = (point.kx == 0 ? 1.0 : 2.0) * in.radial[point.shell];
			ctf[at] = device_transfer[
				static_cast<std::size_t>(i) * in.padded_samples + k
			];
			image[at] = std::complex<double>(x[0], x[1]);
		}
	}
	// Per shift and sample: exp(-2 pi i k . s / n).
	std::vector<std::complex<double>> shift(static_cast<std::size_t>(S) * K);
	for (int t = 0; t < S; ++t)
	{
		for (int k = 0; k < K; ++k)
		{
			const auto point = in.table[k];
			double turns = (point.kx * in.shifts[t * 2]
				+ point.ky * in.shifts[t * 2 + 1]) / n;
			turns -= std::rint(turns);
			shift[static_cast<std::size_t>(t) * K + k] =
				std::polar(1.0, -2.0 * pi * turns);
		}
	}

	reference_result out;
	const auto hypotheses = static_cast<std::size_t>(I) * R * S;
	out.posterior.assign(
		hypotheses, -std::numeric_limits<double>::infinity()
	);
	out.score_scale.assign(hypotheses, 0.0);
	const auto pairs = static_cast<std::size_t>(spec.pair_per_image ? I : 1);
	out.cross = in.cross;
	out.power = in.power;
	out.cross_scale.assign(pairs * columns, 0.0);
	out.power_scale.assign(pairs * columns, 0.0);

	for (int i = 0; i < I; ++i)
	{
		const auto pair = spec.pair_per_image ? i : 0;
		for (int r = 0; r < R; ++r)
		{
			for (int t = 0; t < S; ++t)
			{
				const auto h = (static_cast<std::size_t>(i) * R + r) * S + t;
				const auto prior = in.prior[h];
				const auto hypothesis_weight = in.weights[h];
				const auto scored = !(std::isinf(prior) && prior < 0);
				if (!scored && hypothesis_weight == 0.0)
				{
					continue;
				}
				double score = 0.0;
				double scale = 0.0;
				for (int k = 0; k < K; ++k)
				{
					const auto at = static_cast<std::size_t>(i) * K + k;
					const auto P = ctf[at]
						* slices[static_cast<std::size_t>(r) * K + k]
						* shift[static_cast<std::size_t>(t) * K + k];
					const auto cross = (std::conj(P) * image[at]).real();
					const auto square = std::norm(P);
					const auto moduli = std::abs(P) * std::abs(image[at]);
					score += weight[at] * (2.0 * cross - square);
					scale += std::abs(weight[at]) * (2.0 * moduli + square);
					if (hypothesis_weight != 0.0)
					{
						const auto bin = static_cast<std::size_t>(pair) * columns
							+ in.table[k].shell;
						const auto w = hypothesis_weight * weight[at];
						out.cross[bin] += w * cross;
						out.power[bin] += w * square;
						out.cross_scale[bin] += std::abs(w) * moduli;
						out.power_scale[bin] += std::abs(w) * square;
					}
				}
				if (scored)
				{
					out.posterior[h] = prior + score;
					out.score_scale[h] = scale;
				}
			}
		}
	}
	return out;
}

} // namespace

reference_result compute_reference(
	const case_spec &spec,
	const host_inputs &inputs,
	const std::vector<double> &transfer
)
{
	return spec.double_precision
		? compute<double>(spec, inputs, transfer)
		: compute<float>(spec, inputs, transfer);
}

} // namespace spike
