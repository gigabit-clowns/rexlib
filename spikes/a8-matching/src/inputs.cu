// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP4 spike: the inputs of a case, the windows, the sample table and the
// prepared volume.

#include "spike.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace spike
{

namespace
{

constexpr double pi = 3.14159265358979323846;

// A generator whose draws are the same with every standard library.
class random_source
{
public:
	explicit random_source(std::uint64_t seed) : m_state(seed) {}

	std::uint64_t next()
	{
		std::uint64_t z = (m_state += 0x9e3779b97f4a7c15ull);
		z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
		z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
		return z ^ (z >> 31);
	}

	double uniform()
	{
		return static_cast<double>(next() >> 11) * (1.0 / 9007199254740992.0);
	}

	double uniform(double low, double high)
	{
		return low + (high - low) * uniform();
	}

	double normal()
	{
		const double u = 1.0 - uniform();
		const double v = uniform();
		return std::sqrt(-2.0 * std::log(u)) * std::cos(2.0 * pi * v);
	}

private:
	std::uint64_t m_state;
};

double bessel_i0(double x)
{
	double sum = 1.0;
	double term = 1.0;
	const double quarter = x * x / 4.0;
	for (int k = 1; k < 500; ++k)
	{
		term *= quarter / (static_cast<double>(k) * k);
		sum += term;
		if (term < sum * 1e-18)
		{
			break;
		}
	}
	return sum;
}

} // namespace

window_spec make_window(const std::string &name)
{
	// Beatty et al. 2005: beta for a width W = 2w at an oversampling of 2.
	const auto beatty = [](double half_width)
	{
		const double width = 2.0 * half_width;
		const double sigma = 2.0;
		return pi * std::sqrt(
			(width / sigma) * (width / sigma) * (sigma - 0.5) * (sigma - 0.5)
			- 0.8
		);
	};
	if (name == "box")
	{
		return { window_box, 0.5, 0.0, name };
	}
	if (name == "linear")
	{
		return { window_linear, 1.0, 0.0, name };
	}
	if (name == "kb1.5")
	{
		return { window_kaiser_bessel, 1.5, beatty(1.5), name };
	}
	if (name == "kb2")
	{
		return { window_kaiser_bessel, 2.0, beatty(2.0), name };
	}
	throw std::invalid_argument("unknown window " + name);
}

int get_tap_count(const window_spec &window)
{
	switch (window.kind)
	{
	case window_box:
		return 1;
	case window_linear:
		return 2;
	default:
		return static_cast<int>(std::ceil(2.0 * window.half_width));
	}
}

std::vector<double> make_kaiser_bessel_table(double half_width, double shape)
{
	const auto count =
		static_cast<std::size_t>(std::ceil(half_width * 1024.0));
	const double normalization = 1.0 / bessel_i0(shape);
	std::vector<double> values(count + 3, 0.0);
	for (std::size_t i = 0; i <= count; ++i)
	{
		const double ratio =
			static_cast<double>(i) / static_cast<double>(count);
		values[i] =
			bessel_i0(shape * std::sqrt(1.0 - ratio * ratio)) * normalization;
	}
	return values;
}

std::string case_spec::describe() const
{
	std::ostringstream out;
	out << "n=" << n << " N=" << extent << " " << window.name << " "
		<< (double_precision ? "c128" : "c64") << " I=" << images << " R="
		<< transforms << " T=" << shifts;
	if (last_shell >= 0)
	{
		out << " shell<=" << last_shell;
	}
	if (mask == mask_kind::uniform)
	{
		out << " mask=uniform";
	}
	if (mask == mask_kind::fine)
	{
		out << " mask=fine";
	}
	if (mask == mask_kind::own)
	{
		out << " mask=own";
	}
	if (coarse)
	{
		out << " coarse";
	}
	if (own_lists)
	{
		out << " own-lists";
	}
	if (zero_shell)
	{
		out << " zero-shell";
	}
	if (!pair_per_image)
	{
		out << " one-pair";
	}
	if (packing == packing_kind::by_shell)
	{
		out << " by-shell";
	}
	return out.str();
}

host_inputs make_inputs(const case_spec &spec)
{
	random_source random(spec.seed);
	const int n = spec.n;
	const int h = n / 2 + 1;
	const int I = spec.images;
	const int R = spec.transforms;
	const int T = spec.shifts;
	const auto round = [&](double value)
	{
		return spec.double_precision
			? value
			: static_cast<double>(static_cast<float>(value));
	};

	host_inputs in;
	in.volume_seed = random.next();

	in.transforms.resize(static_cast<std::size_t>(R) * 12);
	for (int r = 0; r < R; ++r)
	{
		double w = random.normal();
		double x = random.normal();
		double y = random.normal();
		double z = random.normal();
		const double norm = std::sqrt(w * w + x * x + y * y + z * z);
		w /= norm;
		x /= norm;
		y /= norm;
		z /= norm;
		const double m[3][3] = {
			{ 1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w) },
			{ 2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w) },
			{ 2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y) }
		};
		for (int row = 0; row < 3; ++row)
		{
			for (int column = 0; column < 3; ++column)
			{
				in.transforms[r * 12 + row * 4 + column] =
					round(m[row][column]);
			}
			in.transforms[r * 12 + row * 4 + 3] =
				round(random.uniform(-2.0, 2.0));
		}
	}

	in.shifts.resize(static_cast<std::size_t>(T) * 2);
	for (auto &value : in.shifts)
	{
		value = round(random.uniform(-3.0, 3.0));
	}

	// 300 kV, Cs 2.7 mm, 7 % of amplitude contrast, 1.2 A pixels: what
	// em::make_ctf_phase_coefficients derives.
	{
		const double wavelength = 0.0196875;
		const double aberration = 2.7 * 1e7;
		const double scale = 1.0 / (static_cast<double>(n) * 1.2);
		const double squared = scale * scale;
		in.defocus_scale = pi * wavelength * squared;
		in.aberration = 0.5 * pi * aberration * wavelength * wavelength
			* wavelength * squared * squared;
		in.amplitude_phase = std::asin(0.07);
	}
	in.ctf.resize(static_cast<std::size_t>(I) * 4);
	for (int i = 0; i < I; ++i)
	{
		const double defocus = random.uniform(8000.0, 25000.0);
		in.ctf[i * 4 + 0] = round(defocus);
		in.ctf[i * 4 + 1] = round(defocus + random.uniform(-400.0, 400.0));
		in.ctf[i * 4 + 2] = round(random.uniform(0.0, pi));
		in.ctf[i * 4 + 3] = 0.0;
	}

	in.last_shell = spec.last_shell < 0
		? n / 2 : std::min(spec.last_shell, n / 2);
	in.radial.assign(h, 0.0);
	for (int s = 0; s <= in.last_shell; ++s)
	{
		in.radial[s] = round(random.uniform(0.5, 2.0));
	}
	if (spec.zero_shell && in.last_shell >= 2)
	{
		in.radial[std::min(5, in.last_shell - 1)] = 0.0;
	}

	in.images.resize(static_cast<std::size_t>(I) * n * h * 2);
	for (auto &value : in.images)
	{
		value = round(random.uniform(-1.0, 1.0));
	}

	const auto hypotheses = static_cast<std::size_t>(I) * R * T;
	in.prior.resize(hypotheses);
	in.weights.resize(hypotheses);
	const double minus_infinity = -std::numeric_limits<double>::infinity();
	std::vector<bool> used(R, false);
	for (int i = 0; i < I; ++i)
	{
		for (int r = 0; r < R; ++r)
		{
			bool live_transform = true;
			if (spec.mask == mask_kind::fine)
			{
				live_transform = random.uniform() < 0.05;
			}
			else if (spec.mask == mask_kind::own)
			{
				live_transform = static_cast<std::int64_t>(r) * I / R == i;
			}
			bool live_pair = false;
			for (int t = 0; t < T; ++t)
			{
				bool live = live_transform;
				if (spec.mask == mask_kind::uniform)
				{
					live = random.uniform() >= 0.95;
				}
				else if (spec.mask == mask_kind::fine)
				{
					live = live && random.uniform() < 0.5;
				}
				const auto index = (static_cast<std::size_t>(i) * R + r) * T + t;
				in.prior[index] =
					live ? round(random.uniform(-10.0, 0.0)) : minus_infinity;
				in.weights[index] =
					live ? round(random.uniform(0.01, 1.0)) : 0.0;
				in.live_hypotheses += live ? 1 : 0;
				live_pair = live_pair || live;
			}
			used[r] = used[r] || live_pair;
			in.live_pairs += live_pair ? 1 : 0;
		}
	}
	in.live_transforms =
		static_cast<int>(std::count(used.begin(), used.end(), true));

	const auto pairs =
		static_cast<std::size_t>(spec.pair_per_image ? I : 1) * h;
	in.cross.resize(pairs);
	in.power.resize(pairs);
	for (std::size_t e = 0; e < pairs; ++e)
	{
		in.cross[e] = round(random.uniform(-1.0, 1.0));
		in.power[e] = round(random.uniform(0.0, 1.0));
	}

	// The scored samples: those extract_slices holds, up to the last shell
	// whose radial weight is not 0.
	in.row_offsets.assign(n + 1, 0);
	for (int row = 0; row < n; ++row)
	{
		in.row_offsets[row] = static_cast<std::int32_t>(in.table.size());
		const auto k_y = rexlib::portable::signed_frequency(row, n);
		for (int k_x = 0; k_x < h; ++k_x)
		{
			const auto shell = rexlib::portable::get_slice_shell(n, k_x, k_y);
			if (shell >= 0 && shell <= in.last_shell)
			{
				in.table.push_back({
					static_cast<std::int16_t>(k_x),
					static_cast<std::int16_t>(k_y),
					static_cast<std::int16_t>(shell),
					0
				});
			}
		}
	}
	in.sample_count = static_cast<int>(in.table.size());
	in.row_offsets[n] = in.sample_count;
	if (spec.packing == packing_kind::by_shell)
	{
		std::stable_sort(
			in.table.begin(), in.table.end(),
			[](const sample_point &a, const sample_point &b)
			{
				return a.shell < b.shell;
			}
		);
		in.segments.assign(in.last_shell + 2, in.sample_count);
		for (int e = in.sample_count - 1; e >= 0; --e)
		{
			in.segments[in.table[e].shell] = e;
		}
		for (int s = in.last_shell; s >= 0; --s)
		{
			in.segments[s] = std::min(in.segments[s], in.segments[s + 1]);
		}
		in.row_offsets.clear();
	}
	in.padded_samples =
		(in.sample_count + stride_samples - 1) / stride_samples
		* stride_samples;
	in.padded_samples = std::max(in.padded_samples, stride_samples);
	in.table.resize(in.padded_samples, sample_point{ 0, 0, -1, 0 });
	return in;
}

template <typename T>
std::vector<slice_state<T>> make_slice_states(
	const case_spec &spec,
	const host_inputs &inputs
)
{
	std::vector<slice_state<T>> states(spec.transforms);
	const double centre = static_cast<double>(spec.n / 2);
	for (int r = 0; r < spec.transforms; ++r)
	{
		const double *at = inputs.transforms.data() + r * 12;
		const std::array<double, 3> x_row = {{ at[0], at[1], at[2] }};
		const std::array<double, 3> y_row = {{ at[4], at[5], at[6] }};
		const rexlib::portable::slice_frame frame(
			x_row, y_row,
			static_cast<double>(spec.extent) / static_cast<double>(spec.n)
		);
		for (int axis = 0; axis < 3; ++axis)
		{
			states[r].x_step[axis] = static_cast<T>(frame.get_x_step()[axis]);
			states[r].y_step[axis] = frame.get_y_step()[axis];
		}
		states[r].phase =
			rexlib::portable::half_spectrum_translation<complex_of<T>>(
				static_cast<std::size_t>(spec.n),
				centre + at[3],
				centre + at[7]
			);
	}
	return states;
}

template std::vector<slice_state<float>> make_slice_states<float>(
	const case_spec &, const host_inputs &);
template std::vector<slice_state<double>> make_slice_states<double>(
	const case_spec &, const host_inputs &);

template <typename T>
std::vector<rexlib::portable::contrast_transfer_function_2d<T>>
make_transfer(const host_inputs &inputs)
{
	const rexlib::portable::ctf_phase_coefficients coefficients(
		inputs.defocus_scale, inputs.aberration, inputs.amplitude_phase
	);
	std::vector<rexlib::portable::contrast_transfer_function_2d<T>> out;
	for (std::size_t i = 0; i < inputs.ctf.size() / 4; ++i)
	{
		const double *p = inputs.ctf.data() + i * 4;
		out.emplace_back(coefficients, p[0], p[1], p[2], p[3]);
	}
	return out;
}

template std::vector<rexlib::portable::contrast_transfer_function_2d<float>>
make_transfer<float>(const host_inputs &);
template std::vector<rexlib::portable::contrast_transfer_function_2d<double>>
make_transfer<double>(const host_inputs &);

void make_shift_tables(
	const case_spec &spec,
	const host_inputs &inputs,
	std::vector<double> &along_x,
	std::vector<double> &along_y
)
{
	const int n = spec.n;
	const int h = n / 2 + 1;
	along_x.resize(static_cast<std::size_t>(spec.shifts) * h * 2);
	along_y.resize(static_cast<std::size_t>(spec.shifts) * n * 2);
	const auto factor = [&](int k, double shift, double *out)
	{
		double turns = static_cast<double>(k) * shift / n;
		turns -= std::rint(turns);
		out[0] = std::cos(2.0 * pi * turns);
		out[1] = std::sin(2.0 * pi * turns);
	};
	for (int t = 0; t < spec.shifts; ++t)
	{
		for (int k_x = 0; k_x < h; ++k_x)
		{
			factor(
				k_x, inputs.shifts[t * 2],
				&along_x[(static_cast<std::size_t>(t) * h + k_x) * 2]
			);
		}
		for (int row = 0; row < n; ++row)
		{
			factor(
				rexlib::portable::signed_frequency(row, n),
				inputs.shifts[t * 2 + 1],
				&along_y[(static_cast<std::size_t>(t) * n + row) * 2]
			);
		}
	}
}

template <typename T>
std::vector<rexlib::portable::half_spectrum_translation<complex_of<T>>>
make_shift_phases(const case_spec &spec, const host_inputs &inputs)
{
	std::vector<rexlib::portable::half_spectrum_translation<complex_of<T>>>
		out;
	for (int t = 0; t < spec.shifts; ++t)
	{
		out.emplace_back(
			static_cast<std::size_t>(spec.n),
			-inputs.shifts[t * 2],
			-inputs.shifts[t * 2 + 1]
		);
	}
	return out;
}

template
std::vector<rexlib::portable::half_spectrum_translation<complex_of<float>>>
make_shift_phases<float>(const case_spec &, const host_inputs &);
template
std::vector<rexlib::portable::half_spectrum_translation<complex_of<double>>>
make_shift_phases<double>(const case_spec &, const host_inputs &);

// ---------------------------------------------------------------------------
// The prepared volume: A7's form, written through a surface.

namespace
{

__device__ inline void write_element(
	cudaSurfaceObject_t surface,
	float real,
	float imaginary,
	int x,
	int y,
	int z
) noexcept
{
	surf3Dwrite(
		make_float2(real, imaginary),
		surface,
		x * static_cast<int>(sizeof(float2)),
		y,
		z
	);
}

__device__ inline void write_element(
	cudaSurfaceObject_t surface,
	double real,
	double imaginary,
	int x,
	int y,
	int z
) noexcept
{
	surf3Dwrite(
		make_int4(
			__double2loint(real),
			__double2hiint(real),
			__double2loint(imaginary),
			__double2hiint(imaginary)
		),
		surface,
		x * static_cast<int>(sizeof(int4)),
		y,
		z
	);
}

template <typename T>
__global__ void prepare_volume_kernel(
	cudaSurfaceObject_t surface,
	std::int32_t extent,
	std::uint64_t seed,
	std::uint32_t width,
	std::uint32_t height,
	std::uint32_t count
)
{
	const auto half = extent / 2;
	const auto index = blockIdx.x * blockDim.x + threadIdx.x;
	if (index < count)
	{
		const auto x = static_cast<std::int32_t>(index % width);
		const auto rest = index / width;
		const auto y = static_cast<std::int32_t>(rest % height);
		const auto z = static_cast<std::int32_t>(rest / height);
		double real;
		double imaginary;
		prepared_volume_value(
			extent, x - guard_planes, y - half, z - half, seed,
			real, imaginary
		);
		write_element(
			surface, static_cast<T>(real), static_cast<T>(imaginary), x, y, z
		);
	}
}

} // namespace

template <typename T>
void launch_prepare_volume(
	cudaSurfaceObject_t surface,
	int extent,
	std::uint64_t seed,
	cudaStream_t stream
)
{
	const std::uint32_t half = extent / 2;
	const std::uint32_t width = half + 1 + guard_planes;
	const std::uint32_t height = 2 * half + 1;
	const std::uint64_t count =
		static_cast<std::uint64_t>(width) * height * height;
	const std::uint64_t blocks = (count + 255) / 256;
	prepare_volume_kernel<T><<<static_cast<unsigned>(blocks), 256, 0, stream>>>(
		surface, extent, seed, width, height,
		static_cast<std::uint32_t>(count)
	);
	SPIKE_CHECK(cudaGetLastError());
}

template void launch_prepare_volume<float>(
	cudaSurfaceObject_t, int, std::uint64_t, cudaStream_t);
template void launch_prepare_volume<double>(
	cudaSurfaceObject_t, int, std::uint64_t, cudaStream_t);

} // namespace spike
