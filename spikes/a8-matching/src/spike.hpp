// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP4 spike: host-side declarations. Not library code.

#pragma once

#include "common.cuh"

#include <cuda_runtime.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#define SPIKE_CHECK(call)                                                   \
	do                                                                      \
	{                                                                       \
		const cudaError_t spike_status = (call);                            \
		if (spike_status != cudaSuccess)                                    \
		{                                                                   \
			std::fprintf(                                                   \
				stderr, "%s:%d: %s: %s\n", __FILE__, __LINE__, #call,       \
				cudaGetErrorString(spike_status)                            \
			);                                                              \
			std::exit(2);                                                   \
		}                                                                   \
	} while (0)

namespace spike
{

// ---------------------------------------------------------------------------
// The inputs of a case, on the host.

struct window_spec
{
	window_kind kind;
	double half_width;
	double shape; // Kaiser-Bessel beta
	std::string name;
};

window_spec make_window(const std::string &name);
int get_tap_count(const window_spec &window);
// The Kaiser-Bessel table as the library derives it: step_count + 3
// entries, 1024 steps per voxel of half-width.
std::vector<double> make_kaiser_bessel_table(double half_width, double shape);

enum class mask_kind
{
	none,
	// Each hypothesis skipped with a probability of 0.95.
	uniform,
	// As a fine pass: 5 % of the transforms live per image, half of their
	// shifts.
	fine,
	// Each image with transforms of its own: the image i keeps the block
	// i of the R, with every shift.
	own
};

enum class packing_kind
{
	row_major,
	by_shell
};

struct case_spec
{
	std::string group;
	int n = 128;
	int extent = 256;
	window_spec window;
	bool double_precision = false;
	bool coarse = false;
	int images = 8;      // I
	int transforms = 1024; // R
	int shifts = 32;     // T
	// The last shell whose radial weight is not 0; negative for n / 2.
	int last_shell = -1;
	mask_kind mask = mask_kind::none;
	packing_kind packing = packing_kind::row_major;
	// Each image takes its own list of live transforms even when no
	// hypothesis is skipped, as a caller that cannot know it must.
	bool own_lists = false;
	// A shell within the disc with a radial weight of 0.
	bool zero_shell = false;
	// The correlation's accumulators: one pair per image, or one pair.
	bool pair_per_image = true;
	std::uint64_t seed = 1;

	std::string describe() const;
};

struct host_inputs
{
	// Every value is rounded to the type of the case.
	std::vector<double> transforms; // R x 12, [A | t] by rows
	std::vector<double> shifts;     // T x 2
	std::vector<double> ctf;        // I x 4
	std::vector<double> radial;     // n / 2 + 1
	std::vector<double> images;     // I x n x (n / 2 + 1) x 2
	std::vector<double> prior;      // I x R x T, -inf where skipped
	std::vector<double> weights;    // I x R x T, 0 where skipped
	std::vector<double> cross;      // the correlation's accumulators
	std::vector<double> power;
	// The CTF's coefficients for the optics and the pixel size.
	double defocus_scale = 0;
	double aberration = 0;
	double amplitude_phase = 0;
	// The scored samples of a slice.
	std::vector<sample_point> table;
	std::vector<std::int32_t> segments;
	std::vector<std::int32_t> row_offsets;
	int sample_count = 0;
	int padded_samples = 0;
	int last_shell = 0;
	std::uint64_t volume_seed = 0;
	long long live_hypotheses = 0;
	// The transforms with a live hypothesis, and the (image, transform)
	// pairs with one.
	int live_transforms = 0;
	long long live_pairs = 0;
};

host_inputs make_inputs(const case_spec &spec);

template <typename T>
std::vector<slice_state<T>> make_slice_states(
	const case_spec &spec,
	const host_inputs &inputs
);

template <typename T>
std::vector<rexlib::portable::contrast_transfer_function_2d<T>>
make_transfer(const host_inputs &inputs);

// The tables of the phase of each shift along x and along y, in double.
void make_shift_tables(
	const case_spec &spec,
	const host_inputs &inputs,
	std::vector<double> &along_x,
	std::vector<double> &along_y
);

template <typename T>
std::vector<rexlib::portable::half_spectrum_translation<complex_of<T>>>
make_shift_phases(const case_spec &spec, const host_inputs &inputs);

// ---------------------------------------------------------------------------
// Kernels.

template <typename T>
void launch_prepare_volume(
	cudaSurfaceObject_t surface,
	int extent,
	std::uint64_t seed,
	cudaStream_t stream
);

// Stage E.
template <typename T>
void launch_extract(
	const match_case<T> &c,
	int kind,
	bool coarse,
	cudaStream_t stream
);

// Stage Q: m r c X, m r c^2 and the phases of the shifts.
template <typename T>
void launch_image_side(const match_case<T> &c, cudaStream_t stream);

// The fused form's operands, which stage Q does not make.
template <typename T>
void launch_packed_images(const match_case<T> &c, cudaStream_t stream);

// The live transforms of each image, in order.
template <typename T>
void launch_lists(const match_case<T> &c, cudaStream_t stream);

// power[i, r] of the live transforms of each image. With more than one
// segment, the samples are split across blocks, whose parts (segments x I
// x R) a second launch adds in order.
template <typename T>
void launch_power(
	const match_case<T> &c,
	double *power,
	double *parts,
	int segments,
	cudaStream_t stream
);

// M0: reads the slices and the image side, no product.
template <typename T>
void launch_floor(const match_case<T> &c, double *sink, cudaStream_t stream);

enum tensor_mode : int
{
	tensor_none = 0,   // CUDA cores
	tensor_tf32x3 = 1, // three TF32 products for one in float
	tensor_tf32 = 2,   // one TF32 product
	tensor_f64 = 3     // FP64 MMA
};

struct product_options
{
	// 0: 8 shifts x 128 transforms; 1: 32 x 128; 2: 64 x 128; 3: 128 x 64;
	// 4: 256 x 64. complex128 has one shape, 32 x 64.
	int shape = 1;
	// The parts K is split into, each a block's.
	int segments = 1;
	// Add the parts with atomicAdd instead of leaving them for the fold.
	bool atomic = false;
	// Strides (of 16 samples) summed in the type of the products before
	// they go to a double; 0 for never.
	int flush = 0;
	// The products themselves in double.
	bool double_products = false;
	int tensor = tensor_none;
};

// Whether the parts of these options are doubles.
template <typename T>
bool has_double_parts(const product_options &options);

// The cross terms, as parts: segments x I x R x T. False when the
// variant is not built or does not take the case.
template <typename T>
bool launch_product(
	const match_case<T> &c,
	const product_options &options,
	void *parts,
	cudaStream_t stream
);

// The MMA units: whether each was built, and whether it computes a small
// product right on this device.
bool has_tensor_unit(int mode);
bool test_tensor_unit(int mode, cudaStream_t stream);

// log_posterior from the parts and the power; without the power the parts
// hold the score itself.
template <typename T>
void launch_fold(
	const match_case<T> &c,
	const void *parts,
	bool double_parts,
	int segments,
	const double *power,
	T *posterior,
	cudaStream_t stream
);

// M1: the score, fused, into parts of the type of the case. False when
// the shifts do not fit a block.
template <typename T>
bool launch_fused(
	const match_case<T> &c,
	int kind,
	bool coarse,
	bool table,
	T *parts,
	cudaStream_t stream
);

// The score and its scale of chosen hypotheses (i, r, t), in double, from
// the device's own slices and image side.
template <typename T>
void launch_probe(
	const match_case<T> &c,
	const std::int32_t *probes,
	int count,
	double *score,
	double *scale,
	cudaStream_t stream
);

// T'(i t, k), materialised for the speed mark: I T x Kp x (re, im).
template <typename T>
void launch_shifted_images(
	const match_case<T> &c,
	T *values,
	cudaStream_t stream
);

// ---------------------------------------------------------------------------
// The correlation.

template <typename T>
struct correlate_case
{
	match_case<T> m; // marks are the weights, skip is 0
	// Per image and sample: the sums over its transforms and shifts.
	double *sample_cross; // I x Kp
	double *sample_power;
	T *atomic_cross; // I x Kp, K1's
	T *atomic_power;
	// Per image, list position and shell: K3's sums.
	double *pair_cross; // I x R x (last_shell + 1)
	double *pair_power;
	// The accumulators, updated in place: (I or 1) x (n / 2 + 1).
	T *cross;
	T *power;
	std::int32_t pair_per_image;
	// Rows of a slab of the owner walk, and its scratch.
	std::int32_t slab_rows;
	double *slab_cross; // I x slabs x (last_shell + 1)
	double *slab_power;
};

// K1: RELION's wavg, atomics into the sums per sample.
template <typename T>
void launch_correlate_atomic(const correlate_case<T> &c, cudaStream_t stream);
// K2: a thread per (image, sample) adds its transforms and shifts in order.
template <typename T>
void launch_correlate_samples(const correlate_case<T> &c, cudaStream_t stream);
// The shells of the sums per sample into the accumulators: as segments of
// a shell-sorted table, or by the owner walk of a row-major one.
template <typename T>
void launch_shell_sums(
	const correlate_case<T> &c,
	bool from_atomic,
	cudaStream_t stream
);
// K3: the shells of each (image, transform), folded in list order. Takes a
// shell-sorted table.
template <typename T>
void launch_correlate_pairs(const correlate_case<T> &c, cudaStream_t stream);

// ---------------------------------------------------------------------------
// The host reference, in double: the contracts' literal sums.

struct reference_result
{
	std::vector<double> posterior;  // I x R x T
	std::vector<double> score_scale;
	std::vector<double> cross;      // the accumulators after
	std::vector<double> power;
	std::vector<double> cross_scale;
	std::vector<double> power_scale;
};

// transfer: the CTF per image and padded sample as the device evaluated
// it, so that the phase of the CTF, which in float holds a few hundred
// radians at the edge of the spectrum, does not count as a difference.
reference_result compute_reference(
	const case_spec &spec,
	const host_inputs &inputs,
	const std::vector<double> &transfer
);

} // namespace spike
