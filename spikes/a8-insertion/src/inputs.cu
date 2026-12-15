// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP1 spike: the inputs of a case, the windows and the geometry.

#include "spike.hpp"

#include <algorithm>
#include <cmath>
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

struct rotation
{
	double m[3][3];
};

rotation from_quaternion(double w, double x, double y, double z)
{
	const double norm = std::sqrt(w * w + x * x + y * y + z * z);
	w /= norm;
	x /= norm;
	y /= norm;
	z /= norm;
	rotation r;
	r.m[0][0] = 1 - 2 * (y * y + z * z);
	r.m[0][1] = 2 * (x * y - z * w);
	r.m[0][2] = 2 * (x * z + y * w);
	r.m[1][0] = 2 * (x * y + z * w);
	r.m[1][1] = 1 - 2 * (x * x + z * z);
	r.m[1][2] = 2 * (y * z - x * w);
	r.m[2][0] = 2 * (x * z - y * w);
	r.m[2][1] = 2 * (y * z + x * w);
	r.m[2][2] = 1 - 2 * (x * x + y * y);
	return r;
}

rotation uniform_rotation(random_source &random)
{
	return from_quaternion(
		random.normal(), random.normal(), random.normal(), random.normal()
	);
}

rotation multiply(const rotation &a, const rotation &b)
{
	rotation r;
	for (int i = 0; i < 3; ++i)
	{
		for (int j = 0; j < 3; ++j)
		{
			r.m[i][j] = 0;
			for (int k = 0; k < 3; ++k)
			{
				r.m[i][j] += a.m[i][k] * b.m[k][j];
			}
		}
	}
	return r;
}

// A rotation by at most max_degrees about a random axis.
rotation small_rotation(random_source &random, double max_degrees)
{
	double axis[3] = { random.normal(), random.normal(), random.normal() };
	const double norm = std::sqrt(
		axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]
	);
	const double angle = random.uniform() * max_degrees * pi / 180.0;
	const double s = std::sin(angle / 2) / norm;
	return from_quaternion(
		std::cos(angle / 2), axis[0] * s, axis[1] * s, axis[2] * s
	);
}

double bessel_i0(double x)
{
	// The power series; enough terms for x up to about 30.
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
			(width / sigma) * (width / sigma) * (sigma - 0.5) * (sigma - 0.5) - 0.8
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
	const auto count = static_cast<std::size_t>(std::ceil(half_width * 1024.0));
	const double normalization = 1.0 / bessel_i0(shape);
	std::vector<double> values(count + 3, 0.0);
	for (std::size_t i = 0; i <= count; ++i)
	{
		const double ratio = static_cast<double>(i) / static_cast<double>(count);
		values[i] = bessel_i0(shape * std::sqrt(1.0 - ratio * ratio)) * normalization;
	}
	return values;
}

std::string case_spec::describe() const
{
	std::ostringstream out;
	out << "n=" << n << " N=" << extent << " " << window.name << " "
		<< (double_precision ? "c128" : "c64") << " B=" << slices
		<< " K=" << accumulators << " " << (concentrated ? "concentrated" : "uniform");
	if (images != 1 || shifts != 1)
	{
		out << " I=" << images << " T=" << shifts;
	}
	return out.str();
}

host_inputs make_inputs(const case_spec &spec)
{
	random_source random(spec.seed);
	const int transforms = spec.accumulators * spec.slices;
	const int h = spec.n / 2 + 1;
	const std::size_t per_transform = static_cast<std::size_t>(spec.images) * spec.shifts;
	host_inputs in;
	in.rows.resize(static_cast<std::size_t>(transforms) * 6);
	in.translations.resize(static_cast<std::size_t>(transforms) * 2);
	in.shifts.resize(transforms * per_transform * 2);
	in.weights.resize(transforms * per_transform);
	in.radial.resize(h);
	in.active.resize(transforms);
	in.images.resize(
		static_cast<std::size_t>(transforms) * spec.images * spec.n * h * 2
	);

	const rotation base = uniform_rotation(random);
	for (int r = 0; r < transforms; ++r)
	{
		const rotation a = spec.concentrated
			? multiply(small_rotation(random, 3.0), base)
			: uniform_rotation(random);
		for (int row = 0; row < 2; ++row)
		{
			for (int d = 0; d < 3; ++d)
			{
				in.rows[r * 6 + row * 3 + d] = a.m[row][d];
			}
		}
		in.translations[r * 2 + 0] = random.uniform(-2.0, 2.0);
		in.translations[r * 2 + 1] = random.uniform(-2.0, 2.0);
		bool any = false;
		for (std::size_t j = 0; j < per_transform; ++j)
		{
			in.shifts[(r * per_transform + j) * 2 + 0] = random.uniform(-3.0, 3.0);
			in.shifts[(r * per_transform + j) * 2 + 1] = random.uniform(-3.0, 3.0);
			// The fourth transform's weights are 0: it is not read.
			const double w = r == 3 ? 0.0 : random.uniform(0.5, 1.5);
			in.weights[r * per_transform + j] = w;
			any = any || w != 0.0;
		}
		in.active[r] = any ? 1 : 0;
	}
	for (int s = 0; s < h; ++s)
	{
		// The radial weight of shell 5 is 0: its frequencies are not inserted.
		in.radial[s] = s == 5 ? 0.0 : 1.0 + 0.25 * std::cos(static_cast<double>(s));
	}
	for (auto &value : in.images)
	{
		value = random.normal();
	}
	return in;
}

template <typename T>
std::vector<slice_geometry<T>> make_geometry(
	const case_spec &spec,
	const host_inputs &inputs
)
{
	const int transforms = spec.accumulators * spec.slices;
	const double ratio = static_cast<double>(spec.extent) / spec.n;
	std::vector<slice_geometry<T>> result(transforms);
	for (int r = 0; r < transforms; ++r)
	{
		double mx[3];
		double my[3];
		for (int d = 0; d < 3; ++d)
		{
			mx[d] = ratio * inputs.rows[r * 6 + d];
			my[d] = ratio * inputs.rows[r * 6 + 3 + d];
		}
		const double g00 = mx[0] * mx[0] + mx[1] * mx[1] + mx[2] * mx[2];
		const double g01 = mx[0] * my[0] + mx[1] * my[1] + mx[2] * my[2];
		const double g11 = my[0] * my[0] + my[1] * my[1] + my[2] * my[2];
		const double determinant = g00 * g11 - g01 * g01;
		double nu[3] = {
			mx[1] * my[2] - mx[2] * my[1],
			mx[2] * my[0] - mx[0] * my[2],
			mx[0] * my[1] - mx[1] * my[0]
		};
		const double nu_norm = std::sqrt(nu[0] * nu[0] + nu[1] * nu[1] + nu[2] * nu[2]);
		const double mx_norm = std::sqrt(g00);
		slice_geometry<T> &s = result[r];
		double py_reach = 0.0;
		double nu_reach = 0.0;
		int dominant = 0;
		for (int d = 0; d < 3; ++d)
		{
			s.mx[d] = static_cast<T>(mx[d]);
			s.my[d] = static_cast<T>(my[d]);
			const double py = (-g01 * mx[d] + g00 * my[d]) / determinant;
			s.py[d] = static_cast<T>(py);
			py_reach += std::fabs(py);
			s.inverse_mx[d] = std::fabs(mx[d]) > 1e-9 * mx_norm
				? static_cast<T>(1.0 / mx[d]) : T(0);
			nu[d] /= nu_norm;
			s.nu[d] = static_cast<T>(nu[d]);
			nu_reach += std::fabs(nu[d]);
			s.disc[d] = static_cast<T>(
				(spec.n / 2 + 0.5) * std::sqrt(mx[d] * mx[d] + my[d] * my[d])
			);
			if (std::fabs(nu[d]) > std::fabs(nu[dominant]))
			{
				dominant = d;
			}
		}
		s.py_reach = static_cast<T>(py_reach);
		s.nu_reach = static_cast<T>(nu_reach);
		s.dominant = dominant;
		s.active = inputs.active[r];
	}
	return result;
}

template std::vector<slice_geometry<float>> make_geometry<float>(
	const case_spec &, const host_inputs &
);
template std::vector<slice_geometry<double>> make_geometry<double>(
	const case_spec &, const host_inputs &
);

std::int64_t count_inserted_samples(int n, const std::vector<double> &radial)
{
	std::int64_t count = 0;
	for (int k_y = -n / 2; k_y <= n / 2; ++k_y)
	{
		for (int k_x = -n / 2; k_x <= n / 2; ++k_x)
		{
			const int shell = rexlib::portable::get_slice_shell(n, k_x, k_y);
			if (shell >= 0 && radial[shell] != 0.0)
			{
				++count;
			}
		}
	}
	return count;
}

} // namespace spike
