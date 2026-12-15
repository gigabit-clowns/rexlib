// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP1 spike: the driver.
//
//   a8_spike info                 the device, as key=value lines
//   a8_spike check                every variant against the CPU reference
//   a8_spike sweep [--quick] DIR  the measurements: DIR/results.csv, DIR/body.md
//   a8_spike sanitize VARIANT     one small case of one variant

#include "spike.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace spike
{

namespace
{

// ---------------------------------------------------------------------------
// Device memory, with the peak of what the spike holds.

std::size_t live_bytes = 0;
std::size_t peak_bytes = 0;

template <typename T>
class device_array
{
public:
	device_array() = default;
	explicit device_array(std::size_t count) { allocate(count); }
	device_array(const device_array &) = delete;
	device_array &operator=(const device_array &) = delete;
	~device_array() { release(); }

	void allocate(std::size_t count)
	{
		release();
		m_count = count;
		if (count > 0)
		{
			SPIKE_CHECK(cudaMalloc(&m_data, count * sizeof(T)));
			live_bytes += count * sizeof(T);
			peak_bytes = std::max(peak_bytes, live_bytes);
		}
	}

	void release()
	{
		if (m_data != nullptr)
		{
			SPIKE_CHECK(cudaFree(m_data));
			live_bytes -= m_count * sizeof(T);
			m_data = nullptr;
		}
		m_count = 0;
	}

	void upload(const std::vector<T> &host)
	{
		allocate(host.size());
		SPIKE_CHECK(cudaMemcpy(m_data, host.data(), host.size() * sizeof(T), cudaMemcpyHostToDevice));
	}

	void download(std::vector<T> &host) const
	{
		host.resize(m_count);
		SPIKE_CHECK(cudaMemcpy(host.data(), m_data, m_count * sizeof(T), cudaMemcpyDeviceToHost));
	}

	void zero(cudaStream_t stream)
	{
		SPIKE_CHECK(cudaMemsetAsync(m_data, 0, m_count * sizeof(T), stream));
	}

	T *data() const { return m_data; }
	std::size_t size() const { return m_count; }

private:
	T *m_data = nullptr;
	std::size_t m_count = 0;
};

template <typename T>
std::vector<T> convert(const std::vector<double> &values)
{
	return std::vector<T>(values.begin(), values.end());
}

// ---------------------------------------------------------------------------
// Variants.

enum scheme
{
	scheme_floor,
	scheme_scatter,
	scheme_columns,
	scheme_tiles,
	scheme_tile_columns
};

struct variant
{
	std::string name;
	scheme kind;
	int tile;
	int threads;
};

const variant floor_variant{ "S0", scheme_floor, 0, 0 };
const variant scatter_variant{ "S1", scheme_scatter, 0, 0 };
const variant column_variant{ "S2", scheme_columns, 0, 0 };
const variant tile_variant{ "S3", scheme_tiles, 8, 256 };
const variant tile_column_variant{ "S3c", scheme_tile_columns, 8, 128 };

std::vector<variant> default_variants()
{
	return { floor_variant, scatter_variant, column_variant, tile_variant, tile_column_variant };
}

std::vector<variant> tile_points()
{
	return {
		{ "S3/8^3/128", scheme_tiles, 8, 128 },
		{ "S3/16^3/256", scheme_tiles, 16, 256 },
		{ "S3c/8^3/256", scheme_tile_columns, 8, 256 },
		{ "S3c/16^3/256", scheme_tile_columns, 16, 256 },
	};
}

std::vector<variant> checked_variants()
{
	std::vector<variant> all = { scatter_variant, column_variant, tile_variant, tile_column_variant };
	for (const auto &v : tile_points())
	{
		all.push_back(v);
	}
	return all;
}

template <typename T>
bool run_variant(const variant &v, insertion_case<T> c, cudaStream_t stream)
{
	c.tile = v.tile;
	c.threads = v.threads;
	switch (v.kind)
	{
	case scheme_floor:
		launch_s0(c, stream);
		return true;
	case scheme_scatter:
		launch_s1(c, stream);
		return true;
	case scheme_columns:
		launch_s2(c, stream);
		return true;
	case scheme_tiles:
		return launch_s3(c, stream);
	default:
		return launch_s3c(c, stream);
	}
}

bool deterministic(const variant &v)
{
	return v.kind == scheme_tiles || v.kind == scheme_tile_columns;
}

// ---------------------------------------------------------------------------
// One case on the device.

template <typename T>
class device_case
{
public:
	explicit device_case(const case_spec &spec) : m_spec(spec)
	{
		m_inputs = make_inputs(spec);
		m_geometry_host = make_geometry<T>(spec, m_inputs);
		m_geometry.upload(m_geometry_host);
		if (spec.window.kind == window_kaiser_bessel)
		{
			m_table_host = make_kaiser_bessel_table(spec.window.half_width, spec.window.shape);
			m_table.upload(convert<T>(m_table_host));
		}
		int active = 0;
		for (const int a : m_inputs.active)
		{
			active += a;
		}
		m_active = active;
		SPIKE_CHECK(cudaStreamCreate(&m_stream));
	}

	~device_case() { cudaStreamDestroy(m_stream); }

	// Upload the images, run the prepared-slice stage `rounds` times and
	// return its times in ms; the images are released after.
	std::vector<double> prepare(int rounds)
	{
		const int transforms = m_spec.accumulators * m_spec.slices;
		const std::size_t slice_size = static_cast<std::size_t>(m_spec.n) * (m_spec.n / 2 + 1);
		device_array<T> images;
		images.upload(convert<T>(m_inputs.images));
		device_array<T> translations;
		translations.upload(convert<T>(m_inputs.translations));
		device_array<T> shifts;
		shifts.upload(convert<T>(m_inputs.shifts));
		device_array<T> weights;
		weights.upload(convert<T>(m_inputs.weights));
		device_array<T> radial;
		radial.upload(convert<T>(m_inputs.radial));
		m_values.allocate(transforms * slice_size * 2);
		m_weights.allocate(transforms * slice_size);

		prepare_case<T> p{};
		p.n = m_spec.n;
		p.h = m_spec.n / 2 + 1;
		p.transforms = transforms;
		p.images = m_spec.images;
		p.shifts = m_spec.shifts;
		p.images_data = images.data();
		p.translations = translations.data();
		p.shift_data = shifts.data();
		p.weight_data = weights.data();
		p.radial = radial.data();
		p.values = m_values.data();
		p.weights = m_weights.data();

		std::vector<double> times;
		cudaEvent_t begin;
		cudaEvent_t end;
		SPIKE_CHECK(cudaEventCreate(&begin));
		SPIKE_CHECK(cudaEventCreate(&end));
		for (int r = 0; r < std::max(rounds, 1); ++r)
		{
			SPIKE_CHECK(cudaEventRecord(begin, m_stream));
			launch_prepare(p, m_stream);
			SPIKE_CHECK(cudaEventRecord(end, m_stream));
			SPIKE_CHECK(cudaEventSynchronize(end));
			float ms = 0;
			SPIKE_CHECK(cudaEventElapsedTime(&ms, begin, end));
			times.push_back(ms);
		}
		cudaEventDestroy(begin);
		cudaEventDestroy(end);
		return times;
	}

	void allocate_accumulators()
	{
		const std::size_t size = static_cast<std::size_t>(volume_size(m_spec.extent)) * m_spec.accumulators;
		m_numerator.allocate(2 * size);
		m_denominator.allocate(size);
	}

	insertion_case<T> make_case(bool magnitude = false) const
	{
		insertion_case<T> c{};
		c.n = m_spec.n;
		c.h = m_spec.n / 2 + 1;
		c.extent = m_spec.extent;
		c.half_extent = m_spec.extent / 2 + 1;
		c.accumulators = m_spec.accumulators;
		c.slices = m_spec.slices;
		c.geometry = m_geometry.data();
		c.values = m_values.data();
		c.weights = m_weights.data();
		c.numerator = m_numerator.data();
		c.denominator = m_denominator.data();
		c.window.table = m_table.data();
		c.window.step_count = static_cast<std::int32_t>(m_table_host.size()) - 3;
		c.window.half_width = static_cast<T>(m_spec.window.half_width);
		c.window.scale = m_table_host.empty()
			? T(0) : static_cast<T>(c.window.step_count / m_spec.window.half_width);
		c.window.tap_count = get_tap_count(m_spec.window);
		c.window.reach = static_cast<T>(m_spec.window.half_width + 0.01);
		c.kind = m_spec.window.kind;
		c.magnitude = magnitude;
		return c;
	}

	// Zero the accumulators and run once; return ms, or -1 when the
	// configuration does not fit.
	double run(const variant &v, bool magnitude = false)
	{
		m_numerator.zero(m_stream);
		m_denominator.zero(m_stream);
		cudaEvent_t begin;
		cudaEvent_t end;
		SPIKE_CHECK(cudaEventCreate(&begin));
		SPIKE_CHECK(cudaEventCreate(&end));
		SPIKE_CHECK(cudaEventRecord(begin, m_stream));
		const bool ran = run_variant(v, make_case(magnitude), m_stream);
		SPIKE_CHECK(cudaEventRecord(end, m_stream));
		SPIKE_CHECK(cudaEventSynchronize(end));
		SPIKE_CHECK(cudaGetLastError());
		float ms = 0;
		SPIKE_CHECK(cudaEventElapsedTime(&ms, begin, end));
		cudaEventDestroy(begin);
		cudaEventDestroy(end);
		return ran ? ms : -1.0;
	}

	void download(std::vector<T> &numerator, std::vector<T> &denominator) const
	{
		m_numerator.download(numerator);
		m_denominator.download(denominator);
	}

	void download_prepared(std::vector<double> &values, std::vector<double> &weights) const
	{
		std::vector<T> v;
		std::vector<T> w;
		m_values.download(v);
		m_weights.download(w);
		values.assign(v.begin(), v.end());
		weights.assign(w.begin(), w.end());
	}

	const host_inputs &inputs() const { return m_inputs; }
	int active() const { return m_active; }

private:
	case_spec m_spec;
	host_inputs m_inputs;
	std::vector<slice_geometry<T>> m_geometry_host;
	device_array<slice_geometry<T>> m_geometry;
	std::vector<double> m_table_host;
	device_array<T> m_table;
	device_array<T> m_values;
	device_array<T> m_weights;
	device_array<T> m_numerator;
	device_array<T> m_denominator;
	int m_active = 0;
	cudaStream_t m_stream = nullptr;
};

// ---------------------------------------------------------------------------
// Comparisons.

struct comparison
{
	double max_units = 0.0; // max |x - ref| / (eps * scale)
	long long over = 0;     // voxels beyond the threshold
	long long populated = 0;
};

template <typename T, typename R>
comparison compare(
	const std::vector<T> &numerator,
	const std::vector<T> &denominator,
	const std::vector<R> &ref_numerator,
	const std::vector<R> &ref_denominator,
	const std::vector<R> &numerator_scale,
	const std::vector<R> &denominator_scale,
	double eps,
	double threshold
)
{
	comparison out;
	for (std::size_t i = 0; i < denominator.size(); ++i)
	{
		const double d_re = static_cast<double>(numerator[2 * i]) - static_cast<double>(ref_numerator[2 * i]);
		const double d_im = static_cast<double>(numerator[2 * i + 1]) - static_cast<double>(ref_numerator[2 * i + 1]);
		const double d_w = static_cast<double>(denominator[i]) - static_cast<double>(ref_denominator[i]);
		const double num_error = std::sqrt(d_re * d_re + d_im * d_im);
		const double den_error = std::fabs(d_w);
		const double num_scale = static_cast<double>(numerator_scale[i]);
		const double den_scale = static_cast<double>(denominator_scale[i]);
		if (num_scale > 0 || den_scale > 0)
		{
			++out.populated;
		}
		double units = 0.0;
		if (num_error > 0)
		{
			units = std::max(units, num_scale > 0 ? num_error / (eps * num_scale)
				: std::numeric_limits<double>::infinity());
		}
		if (den_error > 0)
		{
			units = std::max(units, den_scale > 0 ? den_error / (eps * den_scale)
				: std::numeric_limits<double>::infinity());
		}
		out.max_units = std::max(out.max_units, units);
		if (units > threshold)
		{
			++out.over;
		}
	}
	return out;
}

template <typename T>
long long count_differing(const std::vector<T> &a, const std::vector<T> &b)
{
	long long count = 0;
	for (std::size_t i = 0; i < a.size(); ++i)
	{
		if (std::memcmp(&a[i], &b[i], sizeof(T)) != 0)
		{
			++count;
		}
	}
	return count;
}

template <typename T>
constexpr double unit_roundoff()
{
	return std::numeric_limits<T>::epsilon() / 2;
}

std::string format_units(double units)
{
	if (std::isinf(units))
	{
		return "inf";
	}
	std::ostringstream out;
	out << std::setprecision(3) << units;
	return out.str();
}

// ---------------------------------------------------------------------------
// check

struct check_case
{
	int n;
	int extent;
	std::string window;
	bool concentrated;
};

template <typename T>
int check_one(const check_case &cc, const std::vector<variant> &variants, std::ostream &log)
{
	case_spec spec;
	spec.group = "check";
	spec.n = cc.n;
	spec.extent = cc.extent;
	spec.window = make_window(cc.window);
	spec.double_precision = sizeof(T) == 8;
	spec.slices = 12;
	spec.accumulators = 2;
	spec.concentrated = cc.concentrated;
	spec.seed = 7;

	device_case<T> dc(spec);
	dc.prepare(1);
	dc.allocate_accumulators();

	int failures = 0;

	// The prepared-slice stage against its double reference.
	std::vector<double> ref_values;
	std::vector<double> ref_weights;
	std::vector<double> magnitudes;
	reference_prepare(spec, dc.inputs(), ref_values, ref_weights, magnitudes);
	std::vector<double> values;
	std::vector<double> weights;
	dc.download_prepared(values, weights);
	{
		const double threshold = 64.0 * spec.n;
		const comparison c = compare(values, weights, ref_values, ref_weights,
			magnitudes, ref_weights, unit_roundoff<T>(), threshold);
		const bool pass = c.over == 0;
		failures += pass ? 0 : 1;
		log << "| " << spec.describe() << " | P | " << format_units(c.max_units)
			<< " | " << c.over << " | - | " << (pass ? "pass" : "FAIL") << " |\n";
	}

	// The insertion of the device's own prepared slices, in double.
	const auto geometry = make_geometry<double>(spec, dc.inputs());
	const reference_result ref = reference_insert(spec, geometry, values, weights);
	const double threshold = 32.0 * spec.extent;
	for (const auto &v : variants)
	{
		std::vector<T> first_num;
		std::vector<T> first_den;
		if (dc.run(v) < 0)
		{
			log << "| " << spec.describe() << " | " << v.name << " | - | - | - | does not fit |\n";
			continue;
		}
		dc.download(first_num, first_den);
		dc.run(v);
		std::vector<T> second_num;
		std::vector<T> second_den;
		dc.download(second_num, second_den);
		const long long differing = count_differing(first_num, second_num)
			+ count_differing(first_den, second_den);
		const comparison c = compare(first_num, first_den, ref.numerator, ref.denominator,
			ref.numerator_scale, ref.denominator_scale, unit_roundoff<T>(), threshold);
		// In float, a box window rounds a position that the double reference
		// rounds the other way at a tie: allow 1 voxel in 10^4.
		const bool ties = spec.window.kind == window_box && sizeof(T) == 4;
		const bool accurate = c.over == 0 || (ties && c.over * 10000 <= c.populated);
		const bool repeatable = !deterministic(v) || differing == 0;
		const bool pass = accurate && repeatable;
		failures += pass ? 0 : 1;
		log << "| " << spec.describe() << " | " << v.name << " | " << format_units(c.max_units)
			<< " | " << c.over << " / " << c.populated << " | " << differing << " | "
			<< (pass ? "pass" : "FAIL") << " |\n";
	}
	return failures;
}

int check()
{
	std::ostringstream log;
	log << "Every variant against the CPU reference in double (the contract's literal sum, "
		"over the device's own prepared slices). Units: |x - ref| / (eps sum|v|), eps the unit "
		"roundoff of the type. Threshold 32 N units (64 n for P). B = 12, K = 2, the fourth "
		"transform's weight 0, shell 5's radial weight 0. 'differing': voxels whose bits differ "
		"between two runs.\n\n";
	log << "| case | variant | max units | over threshold / populated | differing | result |\n";
	log << "|---|---|---|---|---|---|\n";
	int failures = 0;
	const std::vector<check_case> cases = {
		{ 32, 64, "box", false },
		{ 32, 64, "linear", false },
		{ 32, 64, "kb1.5", false },
		{ 32, 64, "kb2", false },
		{ 32, 63, "linear", false },
		{ 32, 63, "kb2", false },
		{ 31, 62, "kb2", false },
		{ 32, 32, "kb2", false },
		{ 32, 64, "kb2", true },
	};
	for (const auto &cc : cases)
	{
		failures += check_one<float>(cc, checked_variants(), log);
		failures += check_one<double>(cc, checked_variants(), log);
	}
	std::cout << log.str();
	std::cout << "\n" << (failures == 0 ? "check: all pass" : "check: FAILURES ") << (failures == 0 ? "" : std::to_string(failures)) << "\n";
	return failures == 0 ? 0 : 1;
}

// ---------------------------------------------------------------------------
// sweep

struct result_row
{
	std::string group;
	case_spec spec;
	std::string variant;
	std::string status;
	long long samples = 0;
	int taps = 0;
	double best_ms = 0;
	double median_ms = 0;
	double worst_ms = 0;
	long long differing = -1;
	double max_units = -1;
	std::string error_reference;
	double peak_mb = 0;
	int rounds = 0;
};

double median(std::vector<double> v)
{
	std::sort(v.begin(), v.end());
	return v.empty() ? 0.0 : (v.size() % 2 ? v[v.size() / 2] : 0.5 * (v[v.size() / 2 - 1] + v[v.size() / 2]));
}

std::size_t estimate_bytes(const case_spec &spec)
{
	const std::size_t t = spec.double_precision ? 8 : 4;
	const std::size_t transforms = static_cast<std::size_t>(spec.accumulators) * spec.slices;
	const std::size_t slice = static_cast<std::size_t>(spec.n) * (spec.n / 2 + 1);
	const std::size_t images = transforms * spec.images * slice * 2 * t;
	const std::size_t prepared = transforms * slice * 3 * t;
	const std::size_t accumulators = static_cast<std::size_t>(volume_size(spec.extent)) * spec.accumulators * 3 * t;
	const std::size_t geometry = transforms * sizeof(slice_geometry<double>);
	return std::max(images + prepared, spec.prepare_only ? 0 : prepared + accumulators) + geometry + (64u << 20);
}

// This is measured on laptops too, whose clocks follow their temperature:
// the GPU is warmed up before the sweep, every variant runs once untimed
// before a case's rounds, the rounds interleave the variants in an order
// rotated from round to round, and every variant is timed at least
// min_rounds times.
struct sweep_settings
{
	int rounds = 5;
	int min_rounds = 3;
	double long_run_ms = 20000.0; // beyond this, min_rounds timed rounds
	double warm_up_seconds = 20.0;
};

template <typename T>
void run_case(const case_spec &spec, const sweep_settings &settings, std::vector<result_row> &rows)
{
	result_row base;
	base.group = spec.group;
	base.spec = spec;
	base.taps = get_tap_count(spec.window);

	std::size_t free_bytes = 0;
	std::size_t total_bytes = 0;
	SPIKE_CHECK(cudaMemGetInfo(&free_bytes, &total_bytes));
	if (estimate_bytes(spec) > free_bytes * 0.92)
	{
		result_row row = base;
		row.variant = spec.prepare_only ? "P" : "all";
		std::ostringstream status;
		status << "skipped: needs " << (estimate_bytes(spec) >> 20) << " MiB, " << (free_bytes >> 20) << " free";
		row.status = status.str();
		rows.push_back(row);
		std::cerr << "  " << spec.describe() << ": " << row.status << "\n";
		return;
	}

	peak_bytes = live_bytes;
	device_case<T> dc(spec);
	const std::int64_t per_slice = count_inserted_samples(spec.n, dc.inputs().radial);
	const long long samples = static_cast<long long>(per_slice) * dc.active();

	if (spec.prepare_only)
	{
		const std::vector<double> times = dc.prepare(settings.rounds + 1);
		const std::vector<double> timed(times.begin() + 1, times.end());
		result_row row = base;
		row.variant = "P";
		row.status = "ok";
		row.samples = static_cast<long long>(spec.accumulators) * spec.slices * spec.n * (spec.n / 2 + 1)
			* spec.images * spec.shifts;
		row.best_ms = *std::min_element(timed.begin(), timed.end());
		row.median_ms = median(timed);
		row.worst_ms = *std::max_element(timed.begin(), timed.end());
		row.rounds = static_cast<int>(timed.size());
		row.peak_mb = peak_bytes / 1048576.0;
		rows.push_back(row);
		std::cerr << "  " << spec.describe() << " P: " << row.median_ms << " ms\n";
		return;
	}
	dc.prepare(1);
	dc.allocate_accumulators();

	std::vector<variant> variants = default_variants();
	if (spec.tile_points)
	{
		for (const auto &v : tile_points())
		{
			variants.push_back(v);
		}
	}

	// The reference for the error: S3 in the same type, and S3's pass over
	// magnitudes for the scale.
	std::vector<T> ref_num;
	std::vector<T> ref_den;
	std::vector<T> scale_num;
	std::vector<T> scale_den;
	dc.run(tile_variant, true);
	dc.download(scale_num, scale_den);
	{
		// The magnitude pass leaves the imaginary parts 0; the scale of a
		// voxel is its real part.
		std::vector<T> s(scale_den.size());
		for (std::size_t i = 0; i < s.size(); ++i)
		{
			s[i] = scale_num[2 * i];
		}
		scale_num.swap(s);
	}
	dc.run(tile_variant);
	dc.download(ref_num, ref_den);

	// Warm-up: every variant once; its result is the first of the two
	// compared runs.
	struct state
	{
		std::vector<T> first_num;
		std::vector<T> first_den;
		std::vector<double> times;
		bool fits = true;
		int planned = 0;
		long long differing = -1;
		double max_units = -1;
	};
	std::vector<state> states(variants.size());
	for (std::size_t i = 0; i < variants.size(); ++i)
	{
		const double ms = dc.run(variants[i]);
		if (ms < 0)
		{
			states[i].fits = false;
			continue;
		}
		states[i].planned = ms > settings.long_run_ms ? settings.min_rounds : settings.rounds;
		if (variants[i].kind != scheme_floor)
		{
			dc.download(states[i].first_num, states[i].first_den);
			const comparison c = compare(states[i].first_num, states[i].first_den, ref_num, ref_den,
				scale_num, scale_den, unit_roundoff<T>(), std::numeric_limits<double>::infinity());
			states[i].max_units = c.max_units;
		}
	}
	// Interleaved rounds: in each, every variant once, starting one variant
	// later than the round before, so none always follows the same one.
	for (int r = 0; r < settings.rounds; ++r)
	{
		for (std::size_t j = 0; j < variants.size(); ++j)
		{
			const std::size_t i = (j + static_cast<std::size_t>(r)) % variants.size();
			state &s = states[i];
			if (!s.fits || r >= s.planned)
			{
				continue;
			}
			s.times.push_back(dc.run(variants[i]));
			if (r == 0 && variants[i].kind != scheme_floor)
			{
				std::vector<T> num;
				std::vector<T> den;
				dc.download(num, den);
				s.differing = count_differing(s.first_num, num) + count_differing(s.first_den, den);
				s.first_num.clear();
				s.first_num.shrink_to_fit();
				s.first_den.clear();
				s.first_den.shrink_to_fit();
			}
		}
	}

	for (std::size_t i = 0; i < variants.size(); ++i)
	{
		const state &s = states[i];
		result_row row = base;
		row.variant = variants[i].name;
		row.samples = samples;
		row.peak_mb = peak_bytes / 1048576.0;
		if (!s.fits)
		{
			row.status = "does not fit";
			rows.push_back(row);
			continue;
		}
		row.status = s.planned == settings.rounds ? "ok" : "ok, long runs";
		row.best_ms = *std::min_element(s.times.begin(), s.times.end());
		row.worst_ms = *std::max_element(s.times.begin(), s.times.end());
		row.median_ms = median(s.times);
		row.rounds = static_cast<int>(s.times.size());
		row.differing = s.differing;
		row.max_units = s.max_units;
		row.error_reference = variants[i].kind == scheme_floor ? "" : "S3";
		rows.push_back(row);
		std::cerr << "  " << spec.describe() << " " << row.variant << ": " << row.median_ms << " ms, "
			<< (row.median_ms * 1e6 / std::max(samples, 1LL)) << " ns/sample, differing " << row.differing << "\n";
	}
}

std::vector<case_spec> sweep_cases(bool quick)
{
	std::vector<case_spec> cases;
	case_spec base;
	base.n = 128;
	base.extent = 256;
	base.window = make_window("kb2");
	base.slices = 256;

	if (quick)
	{
		case_spec c = base;
		c.group = "quick";
		c.slices = 64;
		cases.push_back(c);
		c.window = make_window("linear");
		cases.push_back(c);
		c.window = make_window("kb2");
		c.double_precision = true;
		cases.push_back(c);
		c.double_precision = false;
		c.concentrated = true;
		cases.push_back(c);
		case_spec p = base;
		p.group = "quick prepare";
		p.prepare_only = true;
		p.images = 1;
		p.shifts = 16;
		cases.push_back(p);
		return cases;
	}

	{
		case_spec c = base;
		c.group = "base";
		c.tile_points = true;
		cases.push_back(c);
	}
	for (const char *w : { "box", "linear", "kb1.5" })
	{
		case_spec c = base;
		c.group = "window";
		c.window = make_window(w);
		cases.push_back(c);
	}
	{
		case_spec c = base;
		c.group = "type";
		c.double_precision = true;
		cases.push_back(c);
	}
	for (const auto &size : std::vector<std::pair<int, int>>{ { 256, 512 }, { 256, 256 }, { 128, 255 } })
	{
		case_spec c = base;
		c.group = "size";
		c.n = size.first;
		c.extent = size.second;
		cases.push_back(c);
	}
	for (const int b : { 1, 16, 4096 })
	{
		case_spec c = base;
		c.group = "batch";
		c.slices = b;
		cases.push_back(c);
	}
	{
		case_spec c = base;
		c.group = "accumulators";
		c.accumulators = 2;
		cases.push_back(c);
	}
	for (const char *w : { "box", "kb2" })
	{
		for (const bool d : { false, true })
		{
			case_spec c = base;
			c.group = "concentrated";
			c.concentrated = true;
			c.window = make_window(w);
			c.double_precision = d;
			cases.push_back(c);
		}
	}
	{
		case_spec c = base;
		c.group = "large";
		c.n = 256;
		c.extent = 512;
		c.double_precision = true;
		c.slices = 4096;
		cases.push_back(c);
		c.double_precision = false;
		cases.push_back(c);
	}
	for (const bool d : { false, true })
	{
		for (const auto &it : std::vector<std::pair<int, int>>{ { 1, 1 }, { 1, 16 }, { 4, 16 } })
		{
			case_spec c = base;
			c.group = "prepare";
			c.prepare_only = true;
			c.double_precision = d;
			c.images = it.first;
			c.shifts = it.second;
			cases.push_back(c);
		}
	}
	return cases;
}

std::string csv_header()
{
	return "group,n,N,window,type,B,K,orientations,I,T,variant,status,samples,taps,rounds,best_ms,median_ms,worst_ms,"
		"best_ns_per_sample,median_ns_per_sample,median_ns_per_tap,differing_voxels,max_error_units,"
		"error_reference,peak_device_mb";
}

std::string csv_row(const result_row &r)
{
	std::ostringstream out;
	const auto &s = r.spec;
	const double per = r.samples > 0 ? 1e6 / r.samples : 0.0;
	const double taps = std::pow(static_cast<double>(r.taps), s.prepare_only ? 0 : 3);
	out << r.group << "," << s.n << "," << s.extent << "," << s.window.name << ","
		<< (s.double_precision ? "c128" : "c64") << "," << s.slices << "," << s.accumulators << ","
		<< (s.concentrated ? "concentrated" : "uniform") << "," << s.images << "," << s.shifts << ","
		<< r.variant << ",\"" << r.status << "\"," << r.samples << "," << r.taps << "," << r.rounds << ","
		<< std::setprecision(6) << r.best_ms << "," << r.median_ms << "," << r.worst_ms << "," << r.best_ms * per << ","
		<< r.median_ms * per << "," << r.median_ms * per / taps << "," << r.differing << ","
		<< (r.max_units < 0 ? std::string() : format_units(r.max_units)) << "," << r.error_reference << ","
		<< std::setprecision(5) << r.peak_mb;
	return out.str();
}

std::string fixed(double value, int digits)
{
	std::ostringstream out;
	out << std::fixed << std::setprecision(digits) << value;
	return out.str();
}

// One table per group: median ns per inserted sample per variant, the
// ratios of the deterministic variants to the atomic ones, and the bits.
std::string markdown(const std::vector<result_row> &rows)
{
	std::ostringstream md;
	std::vector<std::string> groups;
	for (const auto &r : rows)
	{
		if (std::find(groups.begin(), groups.end(), r.group) == groups.end())
		{
			groups.push_back(r.group);
		}
	}
	for (const auto &g : groups)
	{
		md << "### " << g << "\n\n";
		std::vector<std::string> cases;
		std::map<std::string, std::map<std::string, const result_row *>> table;
		std::vector<std::string> variant_names;
		bool prepare = false;
		for (const auto &r : rows)
		{
			if (r.group != g)
			{
				continue;
			}
			const std::string key = r.spec.describe();
			if (std::find(cases.begin(), cases.end(), key) == cases.end())
			{
				cases.push_back(key);
			}
			if (std::find(variant_names.begin(), variant_names.end(), r.variant) == variant_names.end())
			{
				variant_names.push_back(r.variant);
			}
			table[key][r.variant] = &r;
			prepare = prepare || r.spec.prepare_only;
		}
		if (prepare)
		{
			md << "Prepared-slice stage alone: median ns per (element x image x shift), best in brackets.\n\n";
			md << "| case | ns | status |\n|---|---|---|\n";
			for (const auto &c : cases)
			{
				const result_row *r = table[c].begin()->second;
				const double per = r->samples > 0 ? 1e6 / r->samples : 0.0;
				md << "| " << c << " | " << fixed(r->median_ms * per, 4) << " (" << fixed(r->best_ms * per, 4)
					<< ") | " << r->status << " |\n";
			}
			md << "\n";
			continue;
		}
		md << "Median ns per inserted sample (best in brackets); ratios of medians; differing voxels "
			"between two runs; max error in units of eps sum|v| against S3.\n\n";
		md << "| case |";
		for (const auto &v : variant_names)
		{
			md << " " << v << " |";
		}
		md << " S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |\n|---|";
		for (std::size_t i = 0; i < variant_names.size() + 4; ++i)
		{
			md << "---|";
		}
		md << "\n";
		for (const auto &c : cases)
		{
			md << "| " << c << " |";
			const auto value = [&](const std::string &v) -> double
			{
				const auto it = table[c].find(v);
				if (it == table[c].end() || it->second->samples == 0 || it->second->status.rfind("ok", 0) != 0)
				{
					return -1.0;
				}
				return it->second->median_ms * 1e6 / it->second->samples;
			};
			for (const auto &v : variant_names)
			{
				const auto it = table[c].find(v);
				if (it == table[c].end())
				{
					md << " |";
					continue;
				}
				const result_row &r = *it->second;
				if (r.status.rfind("ok", 0) != 0)
				{
					md << " " << r.status << " |";
					continue;
				}
				const double per = 1e6 / r.samples;
				md << " " << fixed(r.median_ms * per, 3) << " (" << fixed(r.best_ms * per, 3) << ")";
				if (r.differing > 0)
				{
					md << " d=" << r.differing;
				}
				if (r.max_units >= 0)
				{
					md << " e=" << format_units(r.max_units);
				}
				if (r.best_ms > 0 && r.worst_ms > 1.05 * r.best_ms)
				{
					md << " w=" << fixed(r.worst_ms / r.best_ms, 2);
				}
				if (r.rounds < 5)
				{
					md << " r=" << r.rounds;
				}
				md << " |";
			}
			const auto ratio = [&](const std::string &a, const std::string &b)
			{
				const double x = value(a);
				const double y = value(b);
				return x > 0 && y > 0 ? fixed(x / y, 2) : std::string("-");
			};
			md << " " << ratio("S3", "S1") << " | " << ratio("S3c", "S1") << " | " << ratio("S3", "S2") << " | "
				<< ratio("S3c", "S2") << " |\n";
		}
		md << "\n";
	}
	md << "d = voxels whose bits differ between two runs (absent: 0); e = max error units against S3 "
		"(absent for S0); w = worst / best of the timed rounds, when over 1.05; r = timed rounds when fewer than 5.\n";
	return md.str();
}

// Loads the GPU for a while before anything is timed, so the sweep starts
// at the clocks the card holds under sustained load. Returns a line for the
// report: how the base case's S1 and S3 times moved during the warm-up.
std::string warm_up(double seconds)
{
	case_spec spec;
	spec.group = "warm-up";
	spec.window = make_window("kb2");
	spec.slices = 64;
	device_case<float> dc(spec);
	dc.prepare(1);
	dc.allocate_accumulators();
	const auto start = std::chrono::steady_clock::now();
	std::vector<double> scatter;
	std::vector<double> tiles;
	while (std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() < seconds)
	{
		scatter.push_back(dc.run(scatter_variant));
		tiles.push_back(dc.run(tile_variant));
	}
	std::ostringstream out;
	out << "GPU warm-up: " << fixed(seconds, 0) << " s, " << scatter.size()
		<< " pairs of runs of the quick base case (" << spec.describe() << "); S1 went from "
		<< fixed(scatter.front(), 2) << " to " << fixed(scatter.back(), 2) << " ms, S3 from "
		<< fixed(tiles.front(), 2) << " to " << fixed(tiles.back(), 2) << " ms.";
	return out.str();
}

int sweep(bool quick, const std::string &directory)
{
	sweep_settings settings;
	if (quick)
	{
		settings.rounds = 3;
		settings.warm_up_seconds = 5.0;
	}
	std::vector<result_row> rows;
	std::cerr << "warming up the GPU for " << settings.warm_up_seconds << " s\n";
	const std::string warm_up_line = warm_up(settings.warm_up_seconds);
	std::cerr << warm_up_line << "\n";
	const auto start = std::chrono::steady_clock::now();
	for (const auto &spec : sweep_cases(quick))
	{
		std::cerr << spec.group << ": " << spec.describe() << "\n";
		if (spec.double_precision)
		{
			run_case<double>(spec, settings, rows);
		}
		else
		{
			run_case<float>(spec, settings, rows);
		}
	}
	const double minutes = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() / 60.0;

	std::ofstream csv(directory + "/results.csv");
	csv << csv_header() << "\n";
	for (const auto &r : rows)
	{
		csv << csv_row(r) << "\n";
	}
	std::ofstream md(directory + "/body.md");
	md << warm_up_line << "\n\nSweep time after it: " << fixed(minutes, 1) << " min. Each case runs "
		"every variant once untimed, then " << settings.rounds << " interleaved rounds (each round "
		"starts one variant later), at least " << settings.min_rounds << " for runs over "
		<< fixed(settings.long_run_ms / 1000.0, 0) << " s.\n\n" << markdown(rows);
	std::cerr << "sweep: " << fixed(minutes, 1) << " min\n";
	return 0;
}

int info()
{
	int device = 0;
	SPIKE_CHECK(cudaGetDevice(&device));
	cudaDeviceProp p{};
	SPIKE_CHECK(cudaGetDeviceProperties(&p, device));
	char bus[32] = {};
	SPIKE_CHECK(cudaDeviceGetPCIBusId(bus, sizeof bus, device));
	int driver = 0;
	int runtime = 0;
	SPIKE_CHECK(cudaDriverGetVersion(&driver));
	SPIKE_CHECK(cudaRuntimeGetVersion(&runtime));
	int optin = 0;
	SPIKE_CHECK(cudaDeviceGetAttribute(&optin, cudaDevAttrMaxSharedMemoryPerBlockOptin, device));
	std::cout << "name=" << p.name << "\n"
		<< "compute_capability=" << p.major << "." << p.minor << "\n"
		<< "multiprocessors=" << p.multiProcessorCount << "\n"
		<< "memory_mib=" << (p.totalGlobalMem >> 20) << "\n"
		<< "l2_kib=" << (p.l2CacheSize >> 10) << "\n"
		<< "shared_per_block_optin_kib=" << (optin >> 10) << "\n"
		<< "pci_bus_id=" << bus << "\n"
		<< "driver_api=" << driver << "\n"
		<< "runtime=" << runtime << "\n";
	return 0;
}

int sanitize(const std::string &name)
{
	std::vector<variant> all = checked_variants();
	all.push_back(floor_variant);
	for (const auto &v : all)
	{
		if (v.name != name)
		{
			continue;
		}
		for (const char *w : { "box", "kb2" })
		{
			case_spec spec;
			spec.group = "sanitize";
			spec.n = 16;
			spec.extent = 32;
			spec.window = make_window(w);
			spec.slices = 40;
			spec.accumulators = 2;
			device_case<float> dc(spec);
			dc.prepare(1);
			dc.allocate_accumulators();
			dc.run(v);
			case_spec odd = spec;
			odd.extent = 31;
			device_case<double> dd(odd);
			dd.prepare(1);
			dd.allocate_accumulators();
			dd.run(v);
		}
		std::cout << "sanitize " << name << ": ran\n";
		return 0;
	}
	std::cerr << "unknown variant " << name << "\n";
	return 2;
}

} // namespace

} // namespace spike

int main(int argc, char **argv)
{
	const std::vector<std::string> args(argv + 1, argv + argc);
	if (args.empty())
	{
		std::cerr << "usage: a8_spike info | check | sweep [--quick] DIR | sanitize VARIANT\n";
		return 2;
	}
	if (args[0] == "info")
	{
		return spike::info();
	}
	if (args[0] == "check")
	{
		return spike::check();
	}
	if (args[0] == "sweep")
	{
		bool quick = false;
		std::string directory = ".";
		for (std::size_t i = 1; i < args.size(); ++i)
		{
			if (args[i] == "--quick")
			{
				quick = true;
			}
			else
			{
				directory = args[i];
			}
		}
		return spike::sweep(quick, directory);
	}
	if (args[0] == "sanitize" && args.size() == 2)
	{
		return spike::sanitize(args[1]);
	}
	std::cerr << "unknown command\n";
	return 2;
}
