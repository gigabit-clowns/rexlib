// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP1 spike: host-side declarations. Not library code.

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

struct case_spec
{
	std::string group;
	int n = 128;
	int extent = 256;
	window_spec window;
	bool double_precision = false;
	int slices = 256;      // B per accumulator
	int accumulators = 1;  // K
	bool concentrated = false;
	int images = 1;        // I per transform
	int shifts = 1;        // T per image
	// Time only the prepared-slice stage.
	bool prepare_only = false;
	// Also run the S3 and S3c tile and block points.
	bool tile_points = false;
	std::uint64_t seed = 1;

	std::string describe() const;
};

struct host_inputs
{
	// Per transform (K * B of them): A2 (2 x 3) and t2.
	std::vector<double> rows;       // K * B * 6
	std::vector<double> translations; // K * B * 2
	// Per transform, image and shift.
	std::vector<double> shifts;     // K * B * I * T * 2
	std::vector<double> weights;    // K * B * I * T
	std::vector<double> radial;     // n / 2 + 1
	std::vector<double> images;     // K * B * I * n * h * 2
	std::vector<int> active;        // K * B
};

host_inputs make_inputs(const case_spec &spec);

template <typename T>
std::vector<slice_geometry<T>> make_geometry(
	const case_spec &spec,
	const host_inputs &inputs
);

// The count of full-spectrum samples inserted by one active slice.
std::int64_t count_inserted_samples(int n, const std::vector<double> &radial);

// ---------------------------------------------------------------------------
// Kernels.

template <typename T>
struct prepare_case
{
	int n;
	int h;
	int transforms;
	int images;
	int shifts;
	const T *images_data;   // (re, im)
	const T *rows;          // unused by the stage, kept for symmetry
	const T *translations;  // transforms * 2
	const T *shift_data;    // transforms * I * T * 2
	const T *weight_data;   // transforms * I * T
	const T *radial;        // h
	T *values;              // (re, im)
	T *weights;
};

template <typename T> void launch_prepare(const prepare_case<T> &c, cudaStream_t stream);
template <typename T> void launch_s0(const insertion_case<T> &c, cudaStream_t stream);
template <typename T> void launch_s1(const insertion_case<T> &c, cudaStream_t stream);
template <typename T> void launch_s2(const insertion_case<T> &c, cudaStream_t stream);
// Return false when the configuration does not fit the device.
template <typename T> bool launch_s3(const insertion_case<T> &c, cudaStream_t stream);
template <typename T> bool launch_s3c(const insertion_case<T> &c, cudaStream_t stream);

// ---------------------------------------------------------------------------
// The CPU reference, in double, literally the contract.

struct reference_result
{
	std::vector<double> numerator;   // (re, im)
	std::vector<double> denominator;
	// Per voxel: sum of |v| over the terms (no window weight), sum of the
	// |w| over the terms (no window weight either), count of terms.
	std::vector<double> numerator_scale;
	std::vector<double> denominator_scale;
	std::vector<std::int32_t> terms;
};

// The prepared slices in double, from the inputs.
void reference_prepare(
	const case_spec &spec,
	const host_inputs &inputs,
	std::vector<double> &values,
	std::vector<double> &weights,
	std::vector<double> &magnitudes
);

// The insertion of given prepared slices.
reference_result reference_insert(
	const case_spec &spec,
	const std::vector<slice_geometry<double>> &geometry,
	const std::vector<double> &values,
	const std::vector<double> &weights
);

} // namespace spike
