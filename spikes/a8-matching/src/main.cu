// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP4 spike: the driver. a8_match info | unit | check | sweep | sanitize.

#include "spike.hpp"

#ifdef SPIKE_HAS_CUBLAS
	#include <cublas_v2.h>
#endif

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>

namespace spike
{

namespace
{

// ---------------------------------------------------------------------------
// Device memory.

template <typename U>
class device_buffer
{
public:
	device_buffer() = default;
	explicit device_buffer(std::size_t count) { allocate(count); }
	device_buffer(const device_buffer &) = delete;
	device_buffer &operator=(const device_buffer &) = delete;
	~device_buffer() { release(); }

	void allocate(std::size_t count)
	{
		release();
		m_count = count;
		SPIKE_CHECK(cudaMalloc(&m_data, std::max<std::size_t>(count, 1) * sizeof(U)));
	}

	void release()
	{
		if (m_data != nullptr)
		{
			cudaFree(m_data);
			m_data = nullptr;
		}
	}

	template <typename V>
	void upload(const std::vector<V> &values)
	{
		allocate(values.size());
		const std::vector<U> converted(values.begin(), values.end());
		SPIKE_CHECK(cudaMemcpy(
			m_data, converted.data(), converted.size() * sizeof(U),
			cudaMemcpyHostToDevice
		));
	}

	void upload_raw(const void *bytes, std::size_t count)
	{
		allocate(count);
		SPIKE_CHECK(cudaMemcpy(
			m_data, bytes, count * sizeof(U), cudaMemcpyHostToDevice
		));
	}

	std::vector<U> download() const
	{
		std::vector<U> values(m_count);
		SPIKE_CHECK(cudaMemcpy(
			values.data(), m_data, m_count * sizeof(U), cudaMemcpyDeviceToHost
		));
		return values;
	}

	U *get() const { return m_data; }
	std::size_t size() const { return m_count; }

private:
	U *m_data = nullptr;
	std::size_t m_count = 0;
};

// The prepared volume of the last case, kept while the next one takes the
// same.
struct device_volume
{
	int extent = 0;
	bool double_precision = false;
	std::uint64_t seed = 0;
	cudaArray_t array = nullptr;
	cudaTextureObject_t point = 0;
	cudaTextureObject_t linear = 0;
	cudaSurfaceObject_t surface = 0;

	void release()
	{
		if (array != nullptr)
		{
			cudaDestroyTextureObject(point);
			if (linear != 0)
			{
				cudaDestroyTextureObject(linear);
			}
			cudaDestroySurfaceObject(surface);
			cudaFreeArray(array);
			array = nullptr;
			linear = 0;
		}
	}

	static std::size_t get_bytes(int extent, bool double_precision)
	{
		const std::size_t half = extent / 2;
		return (half + 1 + guard_planes) * (2 * half + 1) * (2 * half + 1)
			* (double_precision ? 16 : 8);
	}

	void prepare(
		int new_extent,
		bool new_double,
		std::uint64_t new_seed,
		cudaStream_t stream
	)
	{
		if (array != nullptr && extent == new_extent
			&& double_precision == new_double && seed == new_seed)
		{
			return;
		}
		release();
		extent = new_extent;
		double_precision = new_double;
		seed = new_seed;
		const std::size_t half = extent / 2;
		const auto format = double_precision
			? cudaCreateChannelDesc(32, 32, 32, 32, cudaChannelFormatKindSigned)
			: cudaCreateChannelDesc(32, 32, 0, 0, cudaChannelFormatKindFloat);
		SPIKE_CHECK(cudaMalloc3DArray(
			&array, &format,
			make_cudaExtent(half + 1 + guard_planes, 2 * half + 1, 2 * half + 1),
			cudaArraySurfaceLoadStore
		));
		cudaResourceDesc resource{};
		resource.resType = cudaResourceTypeArray;
		resource.res.array.array = array;
		cudaTextureDesc texture{};
		texture.addressMode[0] = cudaAddressModeBorder;
		texture.addressMode[1] = cudaAddressModeBorder;
		texture.addressMode[2] = cudaAddressModeBorder;
		texture.filterMode = cudaFilterModePoint;
		texture.readMode = cudaReadModeElementType;
		texture.normalizedCoords = 0;
		SPIKE_CHECK(cudaCreateTextureObject(&point, &resource, &texture, nullptr));
		if (!double_precision)
		{
			texture.filterMode = cudaFilterModeLinear;
			SPIKE_CHECK(
				cudaCreateTextureObject(&linear, &resource, &texture, nullptr)
			);
		}
		SPIKE_CHECK(cudaCreateSurfaceObject(&surface, &resource));
		if (double_precision)
		{
			launch_prepare_volume<double>(surface, extent, seed, stream);
		}
		else
		{
			launch_prepare_volume<float>(surface, extent, seed, stream);
		}
		SPIKE_CHECK(cudaStreamSynchronize(stream));
	}
};

device_volume &get_volume()
{
	static device_volume volume;
	return volume;
}

// ---------------------------------------------------------------------------
// A case on the device.

template <typename T>
struct device_case
{
	case_spec spec;
	host_inputs in;
	match_case<T> c{};
	std::size_t hypotheses = 0;

	device_buffer<sample_point> table;
	device_buffer<std::int32_t> segments;
	device_buffer<std::int32_t> row_offsets;
	device_buffer<slice_state<T>> slices;
	device_buffer<T> window_table;
	device_buffer<T> slice_values;
	device_buffer<T> image_data;
	device_buffer<rexlib::portable::contrast_transfer_function_2d<T>> transfer;
	device_buffer<T> radial;
	device_buffer<T> shift_x;
	device_buffer<T> shift_y;
	device_buffer<rexlib::portable::half_spectrum_translation<complex_of<T>>>
		shift_phase;
	device_buffer<T> q;
	device_buffer<T> q_power;
	device_buffer<T> phases;
	device_buffer<T> shifted;
	device_buffer<T> packed_image;
	device_buffer<T> packed_transfer;
	device_buffer<T> packed_weight;
	device_buffer<double> image_power;
	device_buffer<T> prior;
	device_buffer<T> weights;
	device_buffer<std::int32_t> flags;
	device_buffer<std::int32_t> used;
	device_buffer<std::int32_t> chunk_counts;
	device_buffer<std::int32_t> lists;
	device_buffer<std::int32_t> counts;
	device_buffer<double> power;
	device_buffer<double> power_parts;
	device_buffer<double> parts;
	device_buffer<T> fused_parts;
	device_buffer<double> sink;
	device_buffer<T> posterior;

	// The bytes the buffers of a case take, the volume apart.
	static std::size_t get_bytes(
		const case_spec &spec,
		const host_inputs &in,
		int max_segments
	)
	{
		const std::size_t samples = in.padded_samples;
		const std::size_t hypotheses =
			static_cast<std::size_t>(spec.images) * spec.transforms
			* spec.shifts;
		const std::size_t columns = spec.n / 2 + 1;
		return sizeof(T) * (
				2 * samples * spec.transforms
				+ 2 * spec.images * spec.n * columns
				+ 6 * samples * spec.images
				+ 2 * samples * spec.shifts
				+ 4 * hypotheses
			)
			+ 8 * hypotheses * max_segments
			+ (12 + 8 * 64) * static_cast<std::size_t>(spec.images)
				* spec.transforms;
	}

	device_case(
		const case_spec &case_spec_,
		host_inputs inputs,
		int max_segments,
		cudaStream_t stream
	)
		: spec(case_spec_), in(std::move(inputs))
	{
		const std::size_t samples = in.padded_samples;
		const std::size_t I = spec.images;
		const std::size_t R = spec.transforms;
		const std::size_t S = spec.shifts;
		hypotheses = I * R * S;

		auto &volume = get_volume();
		volume.prepare(spec.extent, spec.double_precision, in.volume_seed, stream);

		table.upload_raw(in.table.data(), in.table.size());
		if (!in.segments.empty())
		{
			segments.upload(in.segments);
		}
		if (!in.row_offsets.empty())
		{
			row_offsets.upload(in.row_offsets);
		}
		const auto states = make_slice_states<T>(spec, in);
		slices.upload_raw(states.data(), states.size());
		const auto ctfs = make_transfer<T>(in);
		transfer.upload_raw(ctfs.data(), ctfs.size());
		const auto shift_phases = make_shift_phases<T>(spec, in);
		shift_phase.upload_raw(shift_phases.data(), shift_phases.size());
		std::vector<double> along_x;
		std::vector<double> along_y;
		make_shift_tables(spec, in, along_x, along_y);
		shift_x.upload(along_x);
		shift_y.upload(along_y);
		image_data.upload(in.images);
		radial.upload(in.radial);
		prior.upload(in.prior);
		weights.upload(in.weights);

		slice_values.allocate(R * samples * 2);
		SPIKE_CHECK(cudaMemset(
			slice_values.get(), 0, R * samples * 2 * sizeof(T)
		));
		q.allocate(I * samples * 2);
		q_power.allocate(I * samples);
		phases.allocate(S * samples * 2);
		packed_image.allocate(I * samples * 2);
		packed_transfer.allocate(I * samples);
		packed_weight.allocate(samples);
		image_power.allocate(I);
		flags.allocate(I * R);
		used.allocate(R);
		chunk_counts.allocate(I * ((R + 63) / 64));
		lists.allocate(I * R);
		counts.allocate(I);
		power.allocate(I * R);
		power_parts.allocate(I * R * 64);
		SPIKE_CHECK(cudaMemset(
			power_parts.get(), 0, I * R * 64 * sizeof(double)
		));
		parts.allocate(hypotheses * max_segments);
		fused_parts.allocate(hypotheses);
		sink.allocate((R + I) * (samples / stride_samples));
		posterior.allocate(hypotheses);

		c.n = spec.n;
		c.extent = spec.extent;
		c.images = spec.images;
		c.transforms = spec.transforms;
		c.shifts = spec.shifts;
		c.sample_count = in.sample_count;
		c.padded_samples = in.padded_samples;
		c.last_shell = in.last_shell;
		c.table = table.get();
		c.segments = in.segments.empty() ? nullptr : segments.get();
		c.row_offsets = in.row_offsets.empty() ? nullptr : row_offsets.get();
		c.slices = slices.get();
		c.point = volume.point;
		c.linear = volume.linear;
		c.window.table = nullptr;
		c.window.step_count = 0;
		c.window.scale = T(0);
		c.window.half_width = static_cast<T>(spec.window.half_width);
		c.window.tap_count = get_tap_count(spec.window);
		if (spec.window.kind == window_kaiser_bessel)
		{
			const auto values = make_kaiser_bessel_table(
				spec.window.half_width, spec.window.shape
			);
			window_table.upload(values);
			c.window.table = window_table.get();
			c.window.step_count = static_cast<std::int32_t>(values.size()) - 3;
			c.window.scale = static_cast<T>(
				c.window.step_count / spec.window.half_width
			);
		}
		c.slice_values = slice_values.get();
		c.image_data = image_data.get();
		c.transfer = transfer.get();
		c.radial = radial.get();
		c.shift_x = shift_x.get();
		c.shift_y = shift_y.get();
		c.shift_phase = shift_phase.get();
		c.q = q.get();
		c.q_power = q_power.get();
		c.phases = phases.get();
		c.packed_image = packed_image.get();
		c.packed_transfer = packed_transfer.get();
		c.packed_weight = packed_weight.get();
		c.image_power = image_power.get();
		c.marks = prior.get();
		c.skip = -std::numeric_limits<T>::infinity();
		c.flags = flags.get();
		c.used = spec.mask == mask_kind::none ? nullptr : used.get();
		c.chunk_counts = chunk_counts.get();
		c.lists = lists.get();
		c.counts = counts.get();
		c.shared_lists =
			spec.mask == mask_kind::none && !spec.own_lists ? 1 : 0;
	}
};

// ---------------------------------------------------------------------------
// Timing.

struct run_options
{
	bool quick = false;
	bool without_tf32 = false;
	bool without_f64 = false;
	int rounds = 9;
	double warm_up_seconds = 20.0;
	// The load before every timed launch, in ms; 0 for none.
	double load_milliseconds = 20.0;
	const struct busy_load *load = nullptr;
	std::string csv_path;
	std::string only;
};

struct measurement
{
	std::string name;
	double median = 0;
	double best = 0;
	double worst = 0;
	double work = 0;
	std::string unit;
	// -1: not compared; otherwise the elements that differ between two runs.
	long long differing = -1;
	// Negative: not measured.
	double error = -1;
	bool ran = false;
};

// Arithmetic on every multiprocessor, with no memory traffic.
__global__ void load_kernel(std::uint32_t iterations, float *sink)
{
	auto value = static_cast<float>(threadIdx.x) * 1e-3f;
	for (std::uint32_t i = 0; i < iterations; ++i)
	{
		value = fmaf(value, 0.999f, 0.5f);
	}
	if (threadIdx.x == 0)
	{
		sink[blockIdx.x] = value;
	}
}

// What precedes every timed launch of a sweep, on the same stream: a card
// that sets its clocks by its load is then timed with those of a busy one.
struct busy_load
{
	device_buffer<float> sink;
	unsigned blocks = 0;
	std::uint32_t iterations = 0;

	void launch(cudaStream_t stream) const
	{
		load_kernel<<<blocks, 256, 0, stream>>>(iterations, sink.get());
		SPIKE_CHECK(cudaGetLastError());
	}
};

template <typename F>
double time_once(
	cudaStream_t stream,
	F &&launch,
	const busy_load *load = nullptr
)
{
	cudaEvent_t start;
	cudaEvent_t stop;
	SPIKE_CHECK(cudaEventCreate(&start));
	SPIKE_CHECK(cudaEventCreate(&stop));
	if (load != nullptr)
	{
		load->launch(stream);
	}
	SPIKE_CHECK(cudaEventRecord(start, stream));
	launch();
	SPIKE_CHECK(cudaEventRecord(stop, stream));
	SPIKE_CHECK(cudaEventSynchronize(stop));
	float milliseconds = 0;
	SPIKE_CHECK(cudaEventElapsedTime(&milliseconds, start, stop));
	SPIKE_CHECK(cudaEventDestroy(start));
	SPIKE_CHECK(cudaEventDestroy(stop));
	return milliseconds;
}

struct timed_variant
{
	std::string name;
	// False when the variant is not built or does not take the case.
	std::function<bool()> launch;
	double work = 0;
	std::string unit;
	// Leaves the result of the variant where compare reads it. Null for a
	// stage.
	std::function<void()> finish;
	// The bound of the error of a check, in units of epsilon.
	double tolerance = 1024.0;
	bool coarse = false;
};

// Each variant once untimed, then rounds of all of them, each round
// starting one variant later.
std::vector<measurement> time_variants(
	std::vector<timed_variant> &variants,
	const run_options &options,
	cudaStream_t stream
)
{
	const auto rounds = options.rounds;
	std::vector<measurement> results(variants.size());
	std::vector<std::vector<double>> times(variants.size());
	std::vector<int> own_rounds(variants.size(), rounds);
	for (std::size_t v = 0; v < variants.size(); ++v)
	{
		results[v].name = variants[v].name;
		results[v].work = variants[v].work;
		results[v].unit = variants[v].unit;
		bool ran = false;
		const auto first = time_once(
			stream, [&] { ran = variants[v].launch(); }
		);
		results[v].ran = ran;
		if (first > 10000.0)
		{
			own_rounds[v] = 1;
		}
		else if (first > 2000.0)
		{
			own_rounds[v] = std::min(rounds, 3);
		}
	}
	for (int round = 0; round < rounds; ++round)
	{
		for (std::size_t step = 0; step < variants.size(); ++step)
		{
			const auto v = (step + round) % variants.size();
			if (results[v].ran && round < own_rounds[v])
			{
				times[v].push_back(time_once(
					stream, [&] { variants[v].launch(); }, options.load
				));
			}
		}
	}
	for (std::size_t v = 0; v < variants.size(); ++v)
	{
		if (!times[v].empty())
		{
			std::sort(times[v].begin(), times[v].end());
			results[v].median = times[v][times[v].size() / 2];
			results[v].best = times[v].front();
			results[v].worst = times[v].back();
		}
	}
	return results;
}

// ---------------------------------------------------------------------------
// The report.

struct report
{
	std::ostringstream csv;
	bool failed = false;

	report()
	{
		csv << "group,case,variant,median_ms,best_ms,worst_ms,work,unit,"
			"ns_per_unit,differing,error_eps\n";
	}

	void add(
		const case_spec &spec,
		const std::string &title,
		const std::vector<measurement> &results
	)
	{
		std::cout << "\n#### " << title << "\n\n"
			<< "| Variant | Median ms | Best ms | Worst/best | ns per unit "
			"| Unit | Differing | Error (eps) |\n"
			<< "|---|---:|---:|---:|---:|---|---:|---:|\n";
		for (const auto &m : results)
		{
			if (!m.ran)
			{
				std::cout << "| " << m.name << " | not run | | | | | | |\n";
				continue;
			}
			const auto per_unit = m.work > 0 ? m.median * 1e6 / m.work : 0.0;
			char line[512];
			std::snprintf(
				line, sizeof(line), "| %s | %.3f | %.3f | %.2f | %.4g | %s | ",
				m.name.c_str(), m.median, m.best,
				m.best > 0 ? m.worst / m.best : 0.0, per_unit, m.unit.c_str()
			);
			std::cout << line;
			if (m.differing >= 0)
			{
				std::cout << m.differing;
			}
			std::cout << " | ";
			if (m.error >= 0)
			{
				std::snprintf(line, sizeof(line), "%.3g", m.error);
				std::cout << line;
			}
			std::cout << " |\n";
			csv << spec.group << ',' << '"' << spec.describe() << '"' << ','
				<< '"' << m.name << '"' << ',' << m.median << ',' << m.best
				<< ',' << m.worst << ',' << m.work << ',' << m.unit << ','
				<< per_unit << ',' << m.differing << ',' << m.error << '\n';
		}
		std::cout.flush();
	}
};

double get_epsilon(bool double_precision)
{
	return double_precision
		? std::numeric_limits<double>::epsilon()
		: static_cast<double>(std::numeric_limits<float>::epsilon());
}

template <typename T>
long long count_differing(const std::vector<T> &a, const std::vector<T> &b)
{
	long long differing = 0;
	for (std::size_t i = 0; i < a.size(); ++i)
	{
		differing += std::memcmp(&a[i], &b[i], sizeof(T)) != 0 ? 1 : 0;
	}
	return differing;
}

// ---------------------------------------------------------------------------
// The matching.

struct match_selection
{
	bool stages = true;
	bool fused = true;
	bool every_shape = false;
	bool accumulation = false;
	bool split = false;
	bool coarse = false;
	bool gemm = false;
	// The products with Q p kept in scratch as well.
	bool shifted = false;
	// The host reference, over every hypothesis.
	bool reference = false;
	// For a check: the options a sweep does not time together.
	bool every_option = false;
};

int get_auto_shape(const case_spec &spec, bool shared)
{
	const auto rows = shared ? spec.images * spec.shifts : spec.shifts;
	if (rows <= 8)
	{
		return 0;
	}
	if (rows <= 32)
	{
		return 1;
	}
	return rows <= 64 ? 2 : 3;
}

// The tiles of the product of a case at its own shape: fewer than the
// card has room for is where the split of K is timed.
long get_tile_count(const case_spec &spec, const host_inputs &in)
{
	static const int rows[] = { 8, 32, 64, 128, 256 };
	static const int columns[] = { 128, 128, 128, 64, 64 };
	const bool shared = spec.mask == mask_kind::none && !spec.own_lists;
	const auto shape = get_auto_shape(spec, shared);
	const long tile_rows = spec.double_precision ? 32 : rows[shape];
	const long tile_columns = spec.double_precision ? 64 : columns[shape];
	const long row_tiles = shared
		? (static_cast<long>(spec.images) * spec.shifts + tile_rows - 1)
			/ tile_rows
		: spec.images * ((spec.shifts + tile_rows - 1) / tile_rows);
	const long kept = shared
		? spec.transforms : (in.live_pairs + spec.images - 1) / spec.images;
	return row_tiles * ((kept + tile_columns - 1) / tile_columns);
}

std::string get_shape_name(int shape, bool double_precision)
{
	if (double_precision)
	{
		return "32x64";
	}
	static const char *const names[] = {
		"8x128", "32x128", "64x128", "128x64", "256x64"
	};
	return names[shape];
}

template <typename T>
struct match_runner
{
	device_case<T> &d;
	const run_options &options;
	cudaStream_t stream;
	std::vector<timed_variant> variants;
	// What the host reference gives, when asked for.
	reference_result reference;
	bool has_reference = false;
	bool slices_are_coarse = false;

	void extract(bool coarse)
	{
		launch_extract(d.c, d.spec.window.kind, coarse, stream);
		slices_are_coarse = coarse;
	}

	// The slices and what is derived from them.
	void set_slices(bool coarse)
	{
		extract(coarse);
		launch_power(d.c, d.power.get(), nullptr, 1, stream);
	}

	// The CTF as the device evaluated it, per image and sample.
	std::vector<double> get_transfer()
	{
		launch_packed_images(d.c, stream);
		const auto values = d.packed_transfer.download();
		return std::vector<double>(values.begin(), values.end());
	}

	double get_pair_work() const
	{
		return static_cast<double>(d.in.live_hypotheses) * d.in.sample_count;
	}

	void add_stages(bool coarse)
	{
		const auto &c = d.c;
		const double slice_samples =
			static_cast<double>(d.in.live_transforms) * c.sample_count;
		variants.push_back({
			"E exact", [this] { extract(false); return true; },
			slice_samples, "slice sample", nullptr
		});
		if (coarse)
		{
			variants.push_back({
				"E coarse", [this] { extract(true); return true; },
				slice_samples, "slice sample", nullptr
			});
		}
		variants.push_back({
			"Q image side",
			[this] { launch_image_side(d.c, stream); return true; },
			static_cast<double>(c.images + c.shifts) * c.sample_count,
			"row sample", nullptr
		});
		variants.push_back({
			"L live lists", [this] { launch_lists(d.c, stream); return true; },
			static_cast<double>(d.hypotheses), "hypothesis", nullptr
		});
		variants.push_back({
			"P power",
			[this]
			{
				launch_power(d.c, d.power.get(), nullptr, 1, stream);
				return true;
			},
			static_cast<double>(c.images) * c.transforms * c.sample_count,
			"pair sample", nullptr
		});
		for (const int segments : { 4, 16, 64 })
		{
			variants.push_back({
				"P power K/" + std::to_string(segments),
				[this, segments]
				{
					launch_power(
						d.c, d.power.get(), d.power_parts.get(), segments,
						stream
					);
					return true;
				},
				static_cast<double>(c.images) * c.transforms * c.sample_count,
				"pair sample",
				[this, segments]
				{
					product_options product;
					product.shape =
						get_auto_shape(d.spec, d.c.shared_lists != 0);
					launch_power(
						d.c, d.power.get(), d.power_parts.get(), segments,
						stream
					);
					launch_product(
						get_case(false), product, d.parts.get(), stream
					);
					launch_fold(
						d.c, d.parts.get(), has_double_parts<T>(product), 1,
						d.power.get(), d.posterior.get(), stream
					);
					launch_power(d.c, d.power.get(), nullptr, 1, stream);
				},
				1024.0
			});
		}
		variants.push_back({
			"M0 floor",
			[this] { launch_floor(d.c, d.sink.get(), stream); return true; },
			static_cast<double>(c.transforms + c.images) * c.sample_count,
			"row sample", nullptr
		});
		variants.push_back({
			"F fold",
			[this]
			{
				launch_fold(
					d.c, d.parts.get(), true, 1, d.power.get(),
					d.posterior.get(), stream
				);
				return true;
			},
			static_cast<double>(d.hypotheses), "hypothesis", nullptr
		});
	}

	// The case as a product reads it: with Q p in scratch or without.
	match_case<T> get_case(bool shifted) const
	{
		auto c = d.c;
		c.shifted = shifted ? d.shifted.get() : nullptr;
		return c;
	}

	void add_product(
		const std::string &name,
		product_options product,
		bool shifted = false
	)
	{
		if (d.spec.double_precision)
		{
			product.flush = 0;
			product.double_products = false;
		}
		const auto tolerance = product.tensor == tensor_tf32 ? 65536.0 : 1024.0;
		variants.push_back({
			shifted ? name + ", Q p in scratch" : name,
			[this, product, shifted]
			{
				return launch_product(
					get_case(shifted), product, d.parts.get(), stream
				);
			},
			get_pair_work(), "hypothesis sample",
			[this, product, shifted]
			{
				launch_product(
					get_case(shifted), product, d.parts.get(), stream
				);
				launch_fold(
					d.c, d.parts.get(), has_double_parts<T>(product),
					product.atomic ? 1 : product.segments, d.power.get(),
					d.posterior.get(), stream
				);
			},
			tolerance
		});
	}

	void add_fused(bool table, bool coarse)
	{
		std::string name = table ? "M1t fused, tables" : "M1 fused";
		if (coarse)
		{
			name += ", coarse";
		}
		const auto launch = [this, table, coarse]
		{
			return launch_fused(
				d.c, d.spec.window.kind, coarse, table, d.fused_parts.get(),
				stream
			);
		};
		variants.push_back({
			name, launch, get_pair_work(), "hypothesis sample",
			[this, launch]
			{
				launch();
				launch_fold<T>(
					d.c, d.fused_parts.get(), false, 1, nullptr,
					d.posterior.get(), stream
				);
			},
			coarse ? 1e30 : (table ? 1024.0 : 1e6), coarse
		});
	}

	bool takes_tensor(int mode) const
	{
		if (!has_tensor_unit(mode))
		{
			return false;
		}
		if (mode == tensor_f64)
		{
			return d.spec.double_precision && !options.without_f64;
		}
		return !d.spec.double_precision && !options.without_tf32;
	}

	void add_products(const match_selection &selection)
	{
		const bool wide = d.spec.double_precision;
		const auto shape = get_auto_shape(d.spec, d.c.shared_lists != 0);
		const auto first_shape = selection.every_shape && !wide ? 0 : shape;
		const auto last_shape = selection.every_shape && !wide ? 4 : shape;
		for (int s = first_shape; s <= last_shape; ++s)
		{
			product_options product;
			product.shape = s;
			const auto tile = get_shape_name(s, wide);
			const bool kept = selection.shifted && s == shape;
			add_product("M2 cores " + tile, product);
			if (kept)
			{
				add_product("M2 cores " + tile, product, true);
			}
			if (takes_tensor(tensor_tf32x3))
			{
				product.tensor = tensor_tf32x3;
				add_product("M3 3xTF32 " + tile, product);
				if (kept)
				{
					add_product("M3 3xTF32 " + tile, product, true);
				}
				product.tensor = tensor_tf32;
				add_product("M3 TF32 " + tile, product);
				if (kept)
				{
					add_product("M3 TF32 " + tile, product, true);
				}
			}
			if (takes_tensor(tensor_f64))
			{
				product.tensor = tensor_f64;
				add_product("M3d FP64 MMA " + tile, product);
			}
		}
		if (selection.accumulation && !wide)
		{
			for (const int flush : { 4, 16, 64 })
			{
				product_options product;
				product.shape = shape;
				product.flush = flush;
				const auto name =
					" per " + std::to_string(flush * stride_samples)
					+ " then double";
				add_product("M2 cores" + name, product);
				if (takes_tensor(tensor_tf32x3))
				{
					product.tensor = tensor_tf32x3;
					add_product("M3 3xTF32" + name, product);
				}
			}
			product_options product;
			product.shape = shape;
			product.double_products = true;
			add_product("M2 cores, double products", product);
		}
		if (selection.split)
		{
			for (const int segments : { 4, 16, 64 })
			{
				for (int s = first_shape; s <= last_shape; ++s)
				{
					product_options product;
					product.shape = s;
					product.segments = segments;
					const auto name =
						(first_shape == last_shape
							? std::string() : " " + get_shape_name(s, wide))
						+ " K/" + std::to_string(segments) + " parts";
					add_product("M2 cores" + name, product);
					if (takes_tensor(tensor_tf32x3))
					{
						product.tensor = tensor_tf32x3;
						add_product("M3 3xTF32" + name, product);
						product.tensor = tensor_tf32;
						add_product("M3 TF32" + name, product);
					}
				}
				product_options product;
				product.shape = shape;
				product.segments = segments;
				product.atomic = true;
				const auto name =
					" K/" + std::to_string(segments) + " atomicAdd";
				add_product("M2 cores" + name, product);
				if (takes_tensor(tensor_tf32x3))
				{
					product.tensor = tensor_tf32x3;
					add_product("M3 3xTF32" + name, product);
				}
			}
		}
		if (selection.every_option)
		{
			product_options product;
			product.shape = shape;
			product.segments = 3;
			add_product("M2 cores K/3 parts", product);
			product.atomic = true;
			add_product("M2 cores K/3 atomicAdd", product);
			product.atomic = false;
			product.segments = 1;
			if (!wide)
			{
				product.flush = 2;
				add_product("M2 cores per 32 then double", product);
				product.flush = 0;
				product.double_products = true;
				add_product("M2 cores, double products", product);
				product.double_products = false;
			}
			if (takes_tensor(tensor_tf32x3))
			{
				product.tensor = tensor_tf32;
				product.segments = 3;
				add_product("M3 TF32 K/3 parts", product);
				product.tensor = tensor_tf32x3;
				add_product("M3 3xTF32 K/3 parts", product);
				product.segments = 1;
				product.flush = 2;
				add_product("M3 3xTF32 per 32 then double", product);
			}
		}
	}

	// The posterior of a variant against the double product of the
	// device's own operands at chosen hypotheses, or against the host
	// reference at every one.
	double measure_error(const std::vector<T> &posterior)
	{
		const auto epsilon = get_epsilon(d.spec.double_precision);
		double worst = 0.0;
		if (has_reference)
		{
			for (std::size_t h = 0; h < d.hypotheses; ++h)
			{
				const auto expected = reference.posterior[h];
				const auto got = static_cast<double>(posterior[h]);
				if (std::isinf(expected))
				{
					if (!(std::isinf(got) && got < 0))
					{
						return std::numeric_limits<double>::infinity();
					}
					continue;
				}
				const auto gap = std::abs(got - expected)
					/ (1.0 + reference.score_scale[h]);
				worst = std::max(worst, std::isnan(gap) ? 1e300 : gap);
			}
			return worst / epsilon;
		}

		std::vector<std::int32_t> probes;
		std::vector<std::size_t> chosen;
		const std::size_t wanted = 4096;
		std::uint64_t state = 0x1234567;
		for (std::size_t attempt = 0;
			attempt < wanted * 64 && chosen.size() < wanted; ++attempt)
		{
			state = mix(state);
			const auto h = static_cast<std::size_t>(state % d.hypotheses);
			if (!std::isinf(d.in.prior[h]))
			{
				chosen.push_back(h);
				probes.push_back(static_cast<std::int32_t>(
					h / (static_cast<std::size_t>(d.c.transforms) * d.c.shifts)
				));
				probes.push_back(static_cast<std::int32_t>(
					h / d.c.shifts % d.c.transforms
				));
				probes.push_back(static_cast<std::int32_t>(h % d.c.shifts));
			}
		}
		if (chosen.empty())
		{
			return -1;
		}
		device_buffer<std::int32_t> device_probes;
		device_probes.upload(probes);
		device_buffer<double> score(chosen.size());
		device_buffer<double> scale(chosen.size());
		launch_probe(
			d.c, device_probes.get(), static_cast<int>(chosen.size()),
			score.get(), scale.get(), stream
		);
		const auto scores = score.download();
		const auto scales = scale.download();
		for (std::size_t p = 0; p < chosen.size(); ++p)
		{
			const auto h = chosen[p];
			const auto expected =
				static_cast<double>(static_cast<T>(d.in.prior[h])) + scores[p];
			const auto gap =
				std::abs(static_cast<double>(posterior[h]) - expected)
				/ (1.0 + scales[p]);
			worst = std::max(worst, std::isnan(gap) ? 1e300 : gap);
		}
		return worst / epsilon;
	}

	std::vector<measurement> run(
		const match_selection &selection,
		report &out
	)
	{
		// The state every variant reads.
		extract(false);
		launch_image_side(d.c, stream);
		launch_packed_images(d.c, stream);
		launch_lists(d.c, stream);
		launch_power(d.c, d.power.get(), nullptr, 1, stream);
		SPIKE_CHECK(cudaStreamSynchronize(stream));

		const bool coarse = selection.coarse && !d.spec.double_precision
			&& d.spec.window.kind == window_linear;
		if (selection.stages)
		{
			add_stages(coarse);
		}
		if (selection.shifted)
		{
			const auto count = static_cast<std::size_t>(d.c.images)
				* d.c.shifts * d.c.padded_samples * 2;
			d.shifted.allocate(count);
			launch_shifted_images(d.c, d.shifted.get(), stream);
			variants.push_back({
				"Q p into scratch",
				[this]
				{
					launch_shifted_images(d.c, d.shifted.get(), stream);
					return true;
				},
				static_cast<double>(d.c.images) * d.c.shifts * d.c.sample_count,
				"row sample", nullptr
			});
		}
		add_products(selection);
		if (selection.fused)
		{
			add_fused(false, false);
			add_fused(true, false);
			if (coarse)
			{
				add_fused(false, true);
			}
		}
		if (selection.reference)
		{
			reference = compute_reference(d.spec, d.in, get_transfer());
			has_reference = true;
		}

		auto results = time_variants(variants, options, stream);

		set_slices(false);
		for (std::size_t v = 0; v < variants.size(); ++v)
		{
			if (!results[v].ran || !variants[v].finish)
			{
				continue;
			}
			if (slices_are_coarse != variants[v].coarse)
			{
				set_slices(variants[v].coarse);
			}
			variants[v].finish();
			const auto first = d.posterior.download();
			variants[v].finish();
			const auto second = d.posterior.download();
			results[v].differing = count_differing(first, second);
			// A coarse variant is measured against the exact slices.
			if (slices_are_coarse)
			{
				set_slices(false);
			}
			results[v].error = measure_error(first);
			if (has_reference && !(results[v].error <= variants[v].tolerance))
			{
				out.failed = true;
				std::cout << "FAILED: " << d.spec.describe() << ": "
					<< variants[v].name << ": error " << results[v].error
					<< " eps\n";
			}
		}
		SPIKE_CHECK(cudaStreamSynchronize(stream));
		return results;
	}
};

#ifdef SPIKE_HAS_CUBLAS
// The speed mark: sgemm on the materialised operands, in the default math
// mode and with TF32 allowed.
std::vector<measurement> time_gemm(
	device_case<float> &d,
	const run_options &options,
	cudaStream_t stream
)
{
	const auto rows = static_cast<std::size_t>(d.c.images) * d.c.shifts;
	const auto inner = static_cast<std::size_t>(d.c.padded_samples) * 2;
	std::size_t free_bytes = 0;
	std::size_t total_bytes = 0;
	SPIKE_CHECK(cudaMemGetInfo(&free_bytes, &total_bytes));
	if ((rows * inner + rows * d.c.transforms) * sizeof(float)
		> free_bytes / 2)
	{
		return {};
	}
	device_buffer<float> shifted(rows * inner);
	device_buffer<float> product(rows * d.c.transforms);
	launch_shifted_images(d.c, shifted.get(), stream);
	cublasHandle_t handle;
	if (cublasCreate(&handle) != CUBLAS_STATUS_SUCCESS)
	{
		return {};
	}
	cublasSetStream(handle, stream);
	const float one = 1.0F;
	const float zero = 0.0F;
	const auto work = static_cast<double>(d.hypotheses) * d.in.sample_count;
	std::vector<timed_variant> variants;
	variants.push_back({
		"T' materialised",
		[&] { launch_shifted_images(d.c, shifted.get(), stream); return true; },
		static_cast<double>(rows) * d.in.sample_count, "row sample", nullptr
	});
	for (const bool tensor : { false, true })
	{
		variants.push_back({
			tensor ? "cuBLAS sgemm, TF32 allowed" : "cuBLAS sgemm",
			[&, tensor]
			{
				cublasSetMathMode(
					handle,
					tensor ? CUBLAS_TF32_TENSOR_OP_MATH : CUBLAS_DEFAULT_MATH
				);
				return cublasSgemm(
					handle, CUBLAS_OP_T, CUBLAS_OP_N, static_cast<int>(rows),
					d.c.transforms, static_cast<int>(inner), &one,
					shifted.get(), static_cast<int>(inner),
					d.slice_values.get(), static_cast<int>(inner), &zero,
					product.get(), static_cast<int>(rows)
				) == CUBLAS_STATUS_SUCCESS;
			},
			work, "hypothesis sample", nullptr
		});
	}
	auto results = time_variants(variants, options, stream);
	SPIKE_CHECK(cudaStreamSynchronize(stream));
	cublasDestroy(handle);
	return results;
}
#endif

#ifndef SPIKE_HAS_CUBLAS
std::vector<measurement> time_gemm(
	device_case<float> &,
	const run_options &,
	cudaStream_t
)
{
	return {};
}
#endif

std::vector<measurement> time_gemm(
	device_case<double> &,
	const run_options &,
	cudaStream_t
)
{
	return {};
}

// ---------------------------------------------------------------------------
// The correlation.

template <typename T>
struct correlate_runner
{
	device_case<T> &d;
	const run_options &options;
	cudaStream_t stream;
	correlate_case<T> k{};
	device_buffer<double> sample_cross;
	device_buffer<double> sample_power;
	device_buffer<T> atomic_cross;
	device_buffer<T> atomic_power;
	device_buffer<double> pair_cross;
	device_buffer<double> pair_power;
	device_buffer<double> slab_cross;
	device_buffer<double> slab_power;
	device_buffer<T> cross;
	device_buffer<T> power;

	correlate_runner(
		device_case<T> &device,
		const run_options &run,
		cudaStream_t s
	)
		: d(device), options(run), stream(s)
	{
		const std::size_t I = d.c.images;
		const std::size_t samples = d.c.padded_samples;
		const std::size_t shells = d.c.last_shell + 1;
		k.m = d.c;
		k.m.marks = d.weights.get();
		k.m.skip = T(0);
		k.m.shared_lists = 0;
		sample_cross.allocate(I * samples);
		sample_power.allocate(I * samples);
		atomic_cross.allocate(I * samples);
		atomic_power.allocate(I * samples);
		k.slab_rows = 8;
		const std::size_t slabs = (d.c.n + k.slab_rows - 1) / k.slab_rows;
		slab_cross.allocate(I * slabs * shells);
		slab_power.allocate(I * slabs * shells);
		if (d.c.segments != nullptr)
		{
			pair_cross.allocate(I * d.c.transforms * shells);
			pair_power.allocate(I * d.c.transforms * shells);
		}
		k.sample_cross = sample_cross.get();
		k.sample_power = sample_power.get();
		k.atomic_cross = atomic_cross.get();
		k.atomic_power = atomic_power.get();
		k.pair_cross = pair_cross.get();
		k.pair_power = pair_power.get();
		k.slab_cross = slab_cross.get();
		k.slab_power = slab_power.get();
		k.pair_per_image = d.spec.pair_per_image ? 1 : 0;
		reset();
		k.cross = cross.get();
		k.power = power.get();
	}

	void reset()
	{
		cross.upload(d.in.cross);
		power.upload(d.in.power);
		k.cross = cross.get();
		k.power = power.get();
	}

	double measure_error(const reference_result &reference)
	{
		const auto epsilon = get_epsilon(d.spec.double_precision);
		const auto got_cross = cross.download();
		const auto got_power = power.download();
		const auto columns = static_cast<std::size_t>(d.c.n / 2 + 1);
		double worst = 0.0;
		for (std::size_t e = 0; e < got_cross.size(); ++e)
		{
			if (static_cast<int>(e % columns) > d.c.last_shell)
			{
				continue;
			}
			const auto cross_gap =
				std::abs(static_cast<double>(got_cross[e]) - reference.cross[e])
				/ (1.0 + reference.cross_scale[e]);
			const auto power_gap =
				std::abs(static_cast<double>(got_power[e]) - reference.power[e])
				/ (1.0 + reference.power_scale[e]);
			worst = std::max(worst, std::isnan(cross_gap) ? 1e300 : cross_gap);
			worst = std::max(worst, std::isnan(power_gap) ? 1e300 : power_gap);
		}
		return worst / epsilon;
	}

	std::vector<measurement> run(bool with_reference, report &out)
	{
		launch_lists(k.m, stream);
		launch_extract(k.m, d.spec.window.kind, false, stream);
		launch_image_side(d.c, stream);
		SPIKE_CHECK(cudaStreamSynchronize(stream));

		const auto live =
			static_cast<double>(d.in.live_hypotheses) * d.in.sample_count;
		const auto sample_work =
			static_cast<double>(d.c.images) * d.in.sample_count;
		const std::string shells =
			d.c.segments != nullptr ? "segments" : "owner walk";
		std::vector<timed_variant> variants;
		variants.push_back({
			"L live lists", [this] { launch_lists(k.m, stream); return true; },
			static_cast<double>(d.hypotheses), "hypothesis", nullptr
		});
		variants.push_back({
			"K1 samples, atomicAdd",
			[this] { launch_correlate_atomic(k, stream); return true; },
			live, "hypothesis sample", nullptr
		});
		variants.push_back({
			"K2 samples, owner",
			[this] { launch_correlate_samples(k, stream); return true; },
			live, "hypothesis sample", nullptr
		});
		variants.push_back({
			"shells, " + shells,
			[this] { launch_shell_sums(k, false, stream); return true; },
			sample_work, "image sample", nullptr
		});
		variants.push_back({
			"K1 whole",
			[this]
			{
				launch_correlate_atomic(k, stream);
				launch_shell_sums(k, true, stream);
				return true;
			},
			live, "hypothesis sample",
			[this]
			{
				launch_correlate_atomic(k, stream);
				launch_shell_sums(k, true, stream);
			}
		});
		variants.push_back({
			"K2 whole",
			[this]
			{
				launch_correlate_samples(k, stream);
				launch_shell_sums(k, false, stream);
				return true;
			},
			live, "hypothesis sample",
			[this]
			{
				launch_correlate_samples(k, stream);
				launch_shell_sums(k, false, stream);
			}
		});
		if (d.c.segments != nullptr)
		{
			variants.push_back({
				"K3 whole",
				[this] { launch_correlate_pairs(k, stream); return true; },
				live, "hypothesis sample",
				[this] { launch_correlate_pairs(k, stream); }
			});
		}

		auto results = time_variants(variants, options, stream);

		reference_result reference;
		if (with_reference)
		{
			launch_packed_images(d.c, stream);
			const auto values = d.packed_transfer.download();
			reference = compute_reference(
				d.spec, d.in, std::vector<double>(values.begin(), values.end())
			);
		}
		for (std::size_t v = 0; v < variants.size(); ++v)
		{
			if (!variants[v].finish)
			{
				continue;
			}
			reset();
			variants[v].finish();
			const auto first_cross = cross.download();
			const auto first_power = power.download();
			if (with_reference)
			{
				results[v].error = measure_error(reference);
				if (!(results[v].error <= 4096.0))
				{
					out.failed = true;
					std::cout << "FAILED: " << d.spec.describe() << ": "
						<< variants[v].name << ": error " << results[v].error
						<< " eps\n";
				}
			}
			reset();
			variants[v].finish();
			results[v].differing =
				count_differing(first_cross, cross.download())
				+ count_differing(first_power, power.download());
		}
		return results;
	}
};

// ---------------------------------------------------------------------------
// Cases.

bool fits(const case_spec &spec, const host_inputs &in, int max_segments)
{
	std::size_t free_bytes = 0;
	std::size_t total_bytes = 0;
	SPIKE_CHECK(cudaMemGetInfo(&free_bytes, &total_bytes));
	auto &volume = get_volume();
	std::size_t needed = spec.double_precision
		? device_case<double>::get_bytes(spec, in, max_segments)
		: device_case<float>::get_bytes(spec, in, max_segments);
	if (!(volume.array != nullptr && volume.extent == spec.extent
		&& volume.double_precision == spec.double_precision))
	{
		needed += device_volume::get_bytes(spec.extent, spec.double_precision);
		if (volume.array != nullptr)
		{
			free_bytes += device_volume::get_bytes(
				volume.extent, volume.double_precision
			);
		}
	}
	return needed + (64u << 20) < free_bytes;
}

std::string get_title(const case_spec &spec, const host_inputs &in)
{
	std::ostringstream title;
	title << spec.group << ": " << spec.describe() << " (K = "
		<< in.sample_count << ", live hypotheses = " << in.live_hypotheses;
	if (spec.mask != mask_kind::none)
	{
		title << ", live transforms = " << in.live_transforms;
	}
	title << ")";
	return title.str();
}

// The whole of a matching by each scheme: the medians of its stages and
// of its best plain tile shape.
void print_totals(const std::vector<measurement> &results)
{
	const auto find = [&](const std::string &name)
	{
		for (const auto &m : results)
		{
			if (m.ran && m.name == name)
			{
				return m.median;
			}
		}
		return -1.0;
	};
	const auto best = [&](const std::string &prefix)
	{
		double least = -1.0;
		for (const auto &m : results)
		{
			const bool own = m.name.size() > prefix.size()
				&& m.name.compare(0, prefix.size(), prefix) == 0;
			const bool plain = own
				&& m.name.find_first_not_of("0123456789x", prefix.size())
					== std::string::npos;
			const auto split = m.name.find("K/", prefix.size());
			const bool parts = own && split != std::string::npos
				&& m.name.find_first_not_of("0123456789x ", prefix.size())
					== split
				&& m.name.find(" parts") != std::string::npos;
			if (m.ran && (plain || parts)
				&& (least < 0 || m.median < least))
			{
				least = m.median;
			}
		}
		return least;
	};
	const auto extract = find("E exact");
	if (extract < 0)
	{
		return;
	}
	std::string power_name = "P power";
	for (const char *name : { "P power K/4", "P power K/16", "P power K/64" })
	{
		const auto split = find(name);
		if (split >= 0 && split < find(power_name))
		{
			power_name = name;
		}
	}
	const auto shared = find("Q image side") + find("L live lists")
		+ find(power_name) + find("F fold");
	char line[256];
	std::cout << "\nThe whole, E + Q + L + P + X + F, with " << power_name
		<< ":";
	for (const char *prefix : { "M2 cores ", "M3 3xTF32 ", "M3 TF32 ",
		"M3d FP64 MMA " })
	{
		const auto product = best(prefix);
		if (product >= 0)
		{
			const auto whole = extract + shared + product;
			std::snprintf(
				line, sizeof(line), " %s%.2f ms (E %.0f %%);", prefix, whole,
				100.0 * extract / whole
			);
			std::cout << line;
		}
	}
	const auto coarse = find("E coarse");
	const auto tensor = best("M3 3xTF32 ");
	if (coarse >= 0 && tensor >= 0)
	{
		const auto whole = coarse + shared + tensor;
		std::snprintf(
			line, sizeof(line),
			" with E coarse and M3 3xTF32 %.2f ms (E %.0f %%);", whole,
			100.0 * coarse / whole
		);
		std::cout << line;
	}
	for (const char *name : { "M1 fused", "M1t fused, tables" })
	{
		const auto fused = find(name);
		if (fused >= 0)
		{
			std::snprintf(
				line, sizeof(line), " %s + L + F %.2f ms;", name,
				fused + find("L live lists") + find("F fold")
			);
			std::cout << line;
		}
	}
	std::cout << "\n";
}

template <typename T>
void run_match_typed(
	const case_spec &spec,
	host_inputs in,
	const match_selection &selection,
	const run_options &options,
	report &out,
	cudaStream_t stream
)
{
	const auto title = get_title(spec, in);
	const int max_segments = selection.split ? 64 : 3;
	device_case<T> device(spec, std::move(in), max_segments, stream);
	match_runner<T> runner{ device, options, stream, {}, {}, false, false };
	auto results = runner.run(selection, out);
	if (selection.gemm)
	{
		const auto marks = time_gemm(device, options, stream);
		results.insert(results.end(), marks.begin(), marks.end());
	}
	out.add(spec, title, results);
	print_totals(results);
}

void run_match(
	const case_spec &spec,
	const match_selection &selection,
	const run_options &options,
	report &out,
	cudaStream_t stream
)
{
	if (!options.only.empty() && spec.group != options.only)
	{
		return;
	}
	auto in = make_inputs(spec);
	int device = 0;
	SPIKE_CHECK(cudaGetDevice(&device));
	int multiprocessors = 0;
	SPIKE_CHECK(cudaDeviceGetAttribute(
		&multiprocessors, cudaDevAttrMultiProcessorCount, device
	));
	auto chosen = selection;
	if (get_tile_count(spec, in) < 2L * multiprocessors
		&& fits(spec, in, 64))
	{
		chosen.split = true;
	}
	if (!fits(spec, in, chosen.split ? 64 : 3))
	{
		std::cout << "\n#### " << get_title(spec, in)
			<< "\n\nSkipped: it does not fit the memory of the device.\n";
		return;
	}
	if (spec.double_precision)
	{
		run_match_typed<double>(
			spec, std::move(in), chosen, options, out, stream);
	}
	else
	{
		run_match_typed<float>(
			spec, std::move(in), chosen, options, out, stream);
	}
}

template <typename T>
void run_correlate_typed(
	const case_spec &spec,
	host_inputs in,
	bool with_reference,
	const run_options &options,
	report &out,
	cudaStream_t stream
)
{
	const auto title = get_title(spec, in);
	device_case<T> device(spec, std::move(in), 1, stream);
	correlate_runner<T> runner(device, options, stream);
	out.add(spec, title, runner.run(with_reference, out));
}

void run_correlate(
	const case_spec &spec,
	bool with_reference,
	const run_options &options,
	report &out,
	cudaStream_t stream
)
{
	if (!options.only.empty() && spec.group != options.only)
	{
		return;
	}
	auto in = make_inputs(spec);
	if (!fits(spec, in, 1))
	{
		std::cout << "\n#### " << get_title(spec, in)
			<< "\n\nSkipped: it does not fit the memory of the device.\n";
		return;
	}
	if (spec.double_precision)
	{
		run_correlate_typed<double>(
			spec, std::move(in), with_reference, options, out, stream);
	}
	else
	{
		run_correlate_typed<float>(
			spec, std::move(in), with_reference, options, out, stream);
	}
}

case_spec make_base(const std::string &group)
{
	case_spec spec;
	spec.group = group;
	spec.window = make_window("linear");
	return spec;
}

// ---------------------------------------------------------------------------
// Commands.

int run_info()
{
	cudaDeviceProp properties{};
	SPIKE_CHECK(cudaGetDeviceProperties(&properties, 0));
	std::size_t free_bytes = 0;
	std::size_t total_bytes = 0;
	SPIKE_CHECK(cudaMemGetInfo(&free_bytes, &total_bytes));
	int runtime = 0;
	int driver = 0;
	SPIKE_CHECK(cudaRuntimeGetVersion(&runtime));
	SPIKE_CHECK(cudaDriverGetVersion(&driver));
	std::cout << "- GPU: " << properties.name << "\n"
		<< "- Compute capability: " << properties.major << "."
		<< properties.minor << "\n"
		<< "- Multiprocessors: " << properties.multiProcessorCount << "\n"
		<< "- Memory: " << (total_bytes >> 20) << " MiB, "
		<< (free_bytes >> 20) << " MiB free\n"
		<< "- CUDA runtime: " << runtime / 1000 << "." << runtime % 1000 / 10
		<< ", driver API: " << driver / 1000 << "." << driver % 1000 / 10
		<< ", compiled with CUDA " << CUDART_VERSION / 1000 << "."
		<< CUDART_VERSION % 1000 / 10 << "\n"
		<< "- TF32 MMA unit: "
		<< (has_tensor_unit(tensor_tf32) ? "built" : "not built") << "\n"
		<< "- FP64 MMA unit: "
		<< (has_tensor_unit(tensor_f64) ? "built" : "not built") << "\n"
#ifdef SPIKE_HAS_CUBLAS
		<< "- cuBLAS mark: built\n";
#else
		<< "- cuBLAS mark: not built\n";
#endif
	return 0;
}

// 0: the unit computes a small product right; 1: it does not; 3: it is
// not built.
int run_unit(const std::string &name, cudaStream_t stream)
{
	const auto mode = name == "f64" ? tensor_f64 : tensor_tf32;
	if (!has_tensor_unit(mode))
	{
		std::cout << name << ": not built\n";
		return 3;
	}
	const auto passed = test_tensor_unit(mode, stream);
	std::cout << name << (passed ? ": passed\n" : ": FAILED\n");
	return passed ? 0 : 1;
}

void warm_up(double seconds, cudaStream_t stream)
{
	auto spec = make_base("warm-up");
	spec.images = 2;
	spec.transforms = 256;
	auto in = make_inputs(spec);
	device_case<float> device(spec, std::move(in), 1, stream);
	const auto start = std::chrono::steady_clock::now();
	launch_image_side(device.c, stream);
	launch_lists(device.c, stream);
	while (std::chrono::duration<double>(
		std::chrono::steady_clock::now() - start).count() < seconds)
	{
		launch_extract(device.c, spec.window.kind, false, stream);
		launch_product(
			device.c, product_options{}, device.parts.get(), stream
		);
		SPIKE_CHECK(cudaStreamSynchronize(stream));
	}
}

int run_check(const run_options &options, cudaStream_t stream)
{
	report out;
	run_options quick = options;
	quick.rounds = 1;
	match_selection selection;
	selection.every_shape = true;
	selection.coarse = true;
	selection.reference = true;
	selection.every_option = true;
	selection.shifted = true;

	std::vector<case_spec> cases;
	for (const bool wide : { false, true })
	{
		for (const char *window : { "box", "linear", "kb1.5", "kb2" })
		{
			auto spec = make_base("check");
			spec.n = 32;
			spec.extent = 64;
			spec.window = make_window(window);
			spec.double_precision = wide;
			spec.images = 3;
			spec.transforms = 40;
			spec.shifts = 5;
			spec.mask = mask_kind::uniform;
			spec.own_lists = true;
			cases.push_back(spec);
		}
		auto spec = make_base("check");
		spec.n = 32;
		spec.extent = 63;
		spec.double_precision = wide;
		spec.images = 2;
		spec.transforms = 140;
		spec.shifts = 37;
		cases.push_back(spec);
		spec.n = 33;
		spec.extent = 66;
		spec.shifts = 150;
		spec.transforms = 70;
		spec.mask = mask_kind::fine;
		spec.packing = packing_kind::by_shell;
		cases.push_back(spec);
		spec.n = 32;
		spec.extent = 64;
		spec.shifts = 9;
		spec.images = 5;
		spec.transforms = 33;
		spec.mask = mask_kind::none;
		spec.last_shell = 10;
		spec.zero_shell = true;
		cases.push_back(spec);
		spec.own_lists = true;
		spec.window = make_window("kb1.5");
		spec.packing = packing_kind::row_major;
		spec.shifts = 1;
		cases.push_back(spec);
		spec.own_lists = false;
		spec.window = make_window("linear");
		spec.shifts = 9;
		spec.transforms = 290;
		spec.mask = mask_kind::own;
		cases.push_back(spec);
	}
	for (auto &spec : cases)
	{
		run_match(spec, selection, quick, out, stream);
		spec.mask =
			spec.mask == mask_kind::none ? mask_kind::fine : spec.mask;
		run_correlate(spec, true, quick, out, stream);
		spec.pair_per_image = false;
		run_correlate(spec, true, quick, out, stream);
	}
	std::cout << (out.failed ? "\ncheck: FAILED\n" : "\ncheck: passed\n");
	return out.failed ? 1 : 0;
}

int run_sanitize(const run_options &options, cudaStream_t stream)
{
	report out;
	run_options once = options;
	once.rounds = 1;
	match_selection selection;
	selection.every_shape = true;
	selection.coarse = true;
	selection.every_option = true;
	for (const bool wide : { false, true })
	{
		auto spec = make_base("sanitize");
		spec.n = 32;
		spec.extent = 64;
		spec.double_precision = wide;
		spec.images = 2;
		spec.transforms = 70;
		spec.shifts = 37;
		spec.mask = mask_kind::fine;
		run_match(spec, selection, once, out, stream);
		spec.mask = mask_kind::own;
		run_match(spec, selection, once, out, stream);
		spec.mask = mask_kind::none;
		spec.window = make_window("kb1.5");
		run_match(spec, selection, once, out, stream);
		spec.mask = mask_kind::fine;
		run_correlate(spec, false, once, out, stream);
		spec.packing = packing_kind::by_shell;
		spec.pair_per_image = false;
		run_correlate(spec, false, once, out, stream);
	}
	return 0;
}

// Sizes the load to a given duration on this card.
void set_load(busy_load &load, double milliseconds, cudaStream_t stream)
{
	int device = 0;
	SPIKE_CHECK(cudaGetDevice(&device));
	int multiprocessors = 0;
	SPIKE_CHECK(cudaDeviceGetAttribute(
		&multiprocessors, cudaDevAttrMultiProcessorCount, device
	));
	load.blocks = static_cast<unsigned>(multiprocessors) * 4;
	load.sink.allocate(load.blocks);
	load.iterations = 1u << 16;
	load.launch(stream);
	const auto trial = time_once(stream, [&] { load.launch(stream); });
	load.iterations = static_cast<std::uint32_t>(std::min(
		4.0e9, load.iterations * milliseconds / std::max(trial, 1e-3)
	));
}

int run_sweep(const run_options &given, cudaStream_t stream)
{
	report out;
	warm_up(given.warm_up_seconds, stream);
	auto options = given;
	busy_load load;
	if (options.load_milliseconds > 0)
	{
		set_load(load, options.load_milliseconds, stream);
		options.load = &load;
	}

	match_selection plain;
	match_selection full = plain;
	full.every_shape = true;
	full.accumulation = true;
	full.coarse = true;
	full.gemm = true;
	full.shifted = true;
	full.split = true;

	std::cout << "\n### The base\n";
	run_match(make_base("base"), full, options, out, stream);

	if (!options.quick)
	{
		std::cout << "\n### Sizes\n";
		const std::pair<int, int> sizes[] = {
			{ 256, 512 }, { 128, 128 }, { 129, 257 }
		};
		for (const auto &size : sizes)
		{
			auto spec = make_base("size");
			spec.n = size.first;
			spec.extent = size.second;
			match_selection selection = plain;
			selection.accumulation = size.first == 256;
			selection.every_shape = size.first == 256;
			selection.split = size.first == 256;
			selection.coarse = size.first == 256;
			run_match(spec, selection, options, out, stream);
		}
		for (const char *window : { "kb1.5", "kb2" })
		{
			auto spec = make_base("size");
			spec.n = 256;
			spec.extent = 512;
			spec.window = make_window(window);
			run_match(spec, plain, options, out, stream);
		}

		std::cout << "\n### Last shell\n";
		for (const int shell : { 15, 32 })
		{
			auto spec = make_base("shell");
			spec.last_shell = shell;
			run_match(spec, plain, options, out, stream);
		}

		std::cout << "\n### Images\n";
		for (const int images : { 1, 32 })
		{
			auto spec = make_base("images");
			spec.images = images;
			run_match(spec, plain, options, out, stream);
		}

		std::cout << "\n### Transforms\n";
		for (const int transforms : { 100, 5000 })
		{
			auto spec = make_base("transforms");
			spec.transforms = transforms;
			run_match(spec, plain, options, out, stream);
		}

		std::cout << "\n### Shifts\n";
		for (const int shifts : { 1, 9, 200 })
		{
			auto spec = make_base("shifts");
			spec.shifts = shifts;
			match_selection selection = plain;
			selection.every_shape = true;
			run_match(spec, selection, options, out, stream);
		}
		{
			auto spec = make_base("shifts");
			spec.shifts = 1;
			spec.own_lists = true;
			run_match(spec, plain, options, out, stream);
			spec.shifts = 32;
			run_match(spec, plain, options, out, stream);
		}

		std::cout << "\n### Masks\n";
		for (const auto mask : { mask_kind::uniform, mask_kind::fine })
		{
			auto spec = make_base("mask");
			spec.mask = mask;
			run_match(spec, plain, options, out, stream);
		}

		std::cout << "\n### Transforms of each image's own\n";
		for (const int transforms : { 800, 8192 })
		{
			auto spec = make_base("own");
			spec.transforms = transforms;
			spec.mask = mask_kind::own;
			run_match(spec, plain, options, out, stream);
		}
		{
			auto spec = make_base("own");
			spec.images = 32;
			spec.transforms = 3200;
			spec.mask = mask_kind::own;
			run_match(spec, plain, options, out, stream);
		}

		std::cout << "\n### Windows, weights and packing\n";
		for (const char *window : { "box", "kb1.5", "kb2" })
		{
			auto spec = make_base("window");
			spec.window = make_window(window);
			run_match(spec, plain, options, out, stream);
		}
		{
			auto spec = make_base("packing");
			spec.packing = packing_kind::by_shell;
			match_selection selection = plain;
			selection.coarse = true;
			run_match(spec, selection, options, out, stream);
		}

		std::cout << "\n### Crossings\n";
		{
			auto spec = make_base("crossing");
			spec.images = 1;
			spec.transforms = 5000;
			spec.shifts = 1;
			run_match(spec, plain, options, out, stream);
			spec.images = 32;
			spec.transforms = 100;
			spec.shifts = 200;
			run_match(spec, plain, options, out, stream);
		}
		{
			auto spec = make_base("split");
			spec.n = 256;
			spec.extent = 512;
			spec.images = 1;
			spec.transforms = 128;
			spec.shifts = 9;
			match_selection selection = plain;
			selection.split = true;
			run_match(spec, selection, options, out, stream);
		}

		std::cout << "\n### complex128\n";
		{
			auto spec = make_base("type");
			spec.double_precision = true;
			run_match(spec, plain, options, out, stream);
			spec.n = 256;
			spec.extent = 512;
			spec.transforms = 256;
			run_match(spec, plain, options, out, stream);
		}
	}

	std::cout << "\n### The correlation\n";
	for (const auto packing :
		{ packing_kind::by_shell, packing_kind::row_major })
	{
		auto spec = make_base("correlate");
		spec.packing = packing;
		spec.mask = mask_kind::fine;
		run_correlate(spec, false, options, out, stream);
		if (!options.quick)
		{
			spec.pair_per_image = false;
			run_correlate(spec, false, options, out, stream);
			spec.pair_per_image = true;
			spec.mask = mask_kind::none;
			spec.transforms = 128;
			run_correlate(spec, false, options, out, stream);
		}
	}

	if (!options.csv_path.empty())
	{
		std::ofstream file(options.csv_path);
		file << out.csv.str();
	}
	return 0;
}

} // namespace

} // namespace spike

int main(int argc, char **argv)
{
	using namespace spike;
	const std::string command = argc > 1 ? argv[1] : "";
	run_options options;
	std::string unit;
	for (int a = 2; a < argc; ++a)
	{
		const std::string argument = argv[a];
		if (argument == "--quick")
		{
			options.quick = true;
			options.warm_up_seconds = 5.0;
		}
		else if (argument == "--without-tf32")
		{
			options.without_tf32 = true;
		}
		else if (argument == "--without-f64")
		{
			options.without_f64 = true;
		}
		else if (argument == "--csv" && a + 1 < argc)
		{
			options.csv_path = argv[++a];
		}
		else if (argument == "--only" && a + 1 < argc)
		{
			options.only = argv[++a];
		}
		else if (argument == "--load" && a + 1 < argc)
		{
			options.load_milliseconds = std::atof(argv[++a]);
		}
		else if (argument == "--rounds" && a + 1 < argc)
		{
			options.rounds = std::atoi(argv[++a]);
		}
		else
		{
			unit = argument;
		}
	}

	cudaStream_t stream;
	SPIKE_CHECK(cudaStreamCreate(&stream));
	if (command == "info")
	{
		return run_info();
	}
	if (command == "unit")
	{
		return run_unit(unit, stream);
	}
	if (command == "check")
	{
		return run_check(options, stream);
	}
	if (command == "sanitize")
	{
		return run_sanitize(options, stream);
	}
	if (command == "sweep")
	{
		return run_sweep(options, stream);
	}
	std::cerr << "usage: a8_match info | unit tf32|f64 | check | sanitize | "
		"sweep [--quick] [--csv file] [--only group] [--rounds n] [--load ms] "
		"[--without-tf32] [--without-f64]\n";
	return 64;
}
