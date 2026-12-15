// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP1 spike: the CPU reference, in double, literally the contract of
// insert_slices_operation.hpp. Host code only.

#include "spike.hpp"

#include <cmath>

namespace spike
{

namespace
{

constexpr double pi = 3.14159265358979323846;

template <int Kind>
void insert_with(
	const case_spec &spec,
	const window_parameters<double> &parameters,
	const std::vector<slice_geometry<double>> &geometry,
	const std::vector<double> &values,
	const std::vector<double> &weights,
	reference_result &out
)
{
	const auto window = window_of<Kind, double>::make(parameters, parameters.table);
	const int taps = window.get_tap_count();
	const int n = spec.n;
	const int h = n / 2 + 1;
	const int extent = spec.extent;
	const std::int64_t volume = volume_size(extent);
	const std::int64_t slice_size = static_cast<std::int64_t>(n) * h;

	for (int a = 0; a < spec.accumulators; ++a)
	{
		for (int b = 0; b < spec.slices; ++b)
		{
			const int slice = a * spec.slices + b;
			const slice_geometry<double> &s = geometry[slice];
			if (!s.active)
			{
				continue;
			}
			for (int row = 0; row < n; ++row)
			{
				const int k_y = row_frequency(row, n);
				for (int k_x = 0; k_x < h; ++k_x)
				{
					if (rexlib::portable::get_slice_shell(n, k_x, k_y) < 0)
					{
						continue;
					}
					const std::int64_t element = slice * slice_size + row * h + k_x;
					const double w = weights[element];
					if (w == 0.0)
					{
						continue;
					}
					// An element with k_x > 0 also stands for -k, with the
					// conjugate.
					for (int mirror = 0; mirror < (k_x > 0 ? 2 : 1); ++mirror)
					{
						const double sign = mirror ? -1.0 : 1.0;
						const double v_re = values[2 * element];
						const double v_im = sign * values[2 * element + 1];
						const double magnitude = std::sqrt(v_re * v_re + v_im * v_im);
						double position[3];
						int first[3];
						for (int d = 0; d < 3; ++d)
						{
							position[d] = s.mx[d] * (sign * k_x) + s.my[d] * (sign * k_y);
							first[d] = window.get_first_voxel(position[d]);
						}
						for (int tz = 0; tz < taps; ++tz)
						{
							for (int ty = 0; ty < taps; ++ty)
							{
								for (int tx = 0; tx < taps; ++tx)
								{
									const int g[3] = { first[0] + tx, first[1] + ty, first[2] + tz };
									std::int64_t index;
									if (!find_direct_voxel(extent, g[0], g[1], g[2], index))
									{
										continue;
									}
									const double kappa =
										window.get_weight(first[0], tx, position[0]) *
										window.get_weight(first[1], ty, position[1]) *
										window.get_weight(first[2], tz, position[2]);
									if (kappa == 0.0)
									{
										continue;
									}
									double p_re;
									double p_im;
									voxel_phase<double>(extent, g[0], g[1], g[2], p_re, p_im);
									const std::int64_t at = a * volume + index;
									out.numerator[2 * at] += kappa * (p_re * v_re - p_im * v_im);
									out.numerator[2 * at + 1] += kappa * (p_re * v_im + p_im * v_re);
									out.denominator[at] += kappa * w;
									out.numerator_scale[at] += magnitude;
									out.denominator_scale[at] += std::fabs(w);
									out.terms[at] += 1;
								}
							}
						}
					}
				}
			}
		}
	}
}

} // namespace

void reference_prepare(
	const case_spec &spec,
	const host_inputs &inputs,
	std::vector<double> &values,
	std::vector<double> &weights,
	std::vector<double> &magnitudes
)
{
	const int n = spec.n;
	const int h = n / 2 + 1;
	const int transforms = spec.accumulators * spec.slices;
	const std::size_t slice_size = static_cast<std::size_t>(n) * h;
	const int per_transform = spec.images * spec.shifts;
	const double center = n / 2;
	values.assign(transforms * slice_size * 2, 0.0);
	weights.assign(transforms * slice_size, 0.0);
	magnitudes.assign(transforms * slice_size, 0.0);
	for (int r = 0; r < transforms; ++r)
	{
		for (int row = 0; row < n; ++row)
		{
			const int k_y = row_frequency(row, n);
			for (int k_x = 0; k_x < h; ++k_x)
			{
				const int shell = rexlib::portable::get_slice_shell(n, k_x, k_y);
				if (shell < 0 || inputs.radial[shell] == 0.0)
				{
					continue;
				}
				const double radial = inputs.radial[shell];
				const std::size_t element = r * slice_size + row * h + k_x;
				double re = 0.0;
				double im = 0.0;
				double weight = 0.0;
				double magnitude = 0.0;
				for (int i = 0; i < spec.images; ++i)
				{
					const std::size_t image = (static_cast<std::size_t>(r) * spec.images + i)
						* slice_size + row * h + k_x;
					const double x_re = inputs.images[2 * image];
					const double x_im = inputs.images[2 * image + 1];
					for (int t = 0; t < spec.shifts; ++t)
					{
						const std::size_t j = static_cast<std::size_t>(r) * per_transform
							+ i * spec.shifts + t;
						const double w = inputs.weights[j];
						if (w == 0.0)
						{
							continue;
						}
						const double u_x = center + inputs.translations[r * 2] + inputs.shifts[j * 2];
						const double u_y = center + inputs.translations[r * 2 + 1] + inputs.shifts[j * 2 + 1];
						const double angle = 2.0 * pi * (k_x * u_x + k_y * u_y) / n;
						const double c = std::cos(angle);
						const double s = std::sin(angle);
						re += w * radial * (x_re * c - x_im * s);
						im += w * radial * (x_re * s + x_im * c);
						weight += w * radial;
						magnitude += std::fabs(w * radial) * std::sqrt(x_re * x_re + x_im * x_im);
					}
				}
				values[2 * element] = re;
				values[2 * element + 1] = im;
				weights[element] = weight;
				magnitudes[element] = magnitude;
			}
		}
	}
}

reference_result reference_insert(
	const case_spec &spec,
	const std::vector<slice_geometry<double>> &geometry,
	const std::vector<double> &values,
	const std::vector<double> &weights
)
{
	const std::size_t size = static_cast<std::size_t>(volume_size(spec.extent)) * spec.accumulators;
	reference_result out;
	out.numerator.assign(2 * size, 0.0);
	out.denominator.assign(size, 0.0);
	out.numerator_scale.assign(size, 0.0);
	out.denominator_scale.assign(size, 0.0);
	out.terms.assign(size, 0);

	const std::vector<double> table = spec.window.kind == window_kaiser_bessel
		? make_kaiser_bessel_table(spec.window.half_width, spec.window.shape)
		: std::vector<double>();
	window_parameters<double> parameters{};
	parameters.table = table.empty() ? nullptr : table.data();
	parameters.step_count = static_cast<std::int32_t>(table.size()) - 3;
	parameters.half_width = spec.window.half_width;
	parameters.scale = table.empty() ? 0.0 : parameters.step_count / spec.window.half_width;
	parameters.tap_count = get_tap_count(spec.window);

	switch (spec.window.kind)
	{
	case window_box:
		insert_with<window_box>(spec, parameters, geometry, values, weights, out);
		break;
	case window_linear:
		insert_with<window_linear>(spec, parameters, geometry, values, weights, out);
		break;
	default:
		insert_with<window_kaiser_bessel>(spec, parameters, geometry, values, weights, out);
		break;
	}
	return out;
}

} // namespace spike
