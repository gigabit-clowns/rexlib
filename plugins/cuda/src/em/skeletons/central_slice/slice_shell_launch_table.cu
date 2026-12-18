// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_device.hpp"
#include "slice_matching_launchers.hpp"
#include "slice_shell_statistic.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

namespace
{

using namespace matching;

/// The tile of the shells: a row group is an image, and the columns are
/// taken a kept element at a time.
constexpr std::array<slice_matching_tile, 1> shell_tiles = {{ { 1, 1 } }};

/// The shells of a slice.
__device__ inline std::int32_t shell_count_of(
	const slice_matching_operands &operands
) noexcept
{
	return operands.slice_extent / 2 + 1;
}

/// The units of a run. See slice_shell_statistic.
struct shell_units
{
	/// The kept columns the run touches.
	kept_range columns;
	std::int64_t shifts;
	std::int64_t count;

	__device__ shell_units(
		const slice_matching_operands &operands,
		const slice_matching_device_run &run
	) noexcept
		: columns(get_kept_range(
			run.first_column,
			run.column_count,
			reduced_count_of(operands, slice_matching_group::columns)
		))
		, shifts(
			count_of(operands, slice_matching_group::shifts) /
			reduced_count_of(operands, slice_matching_group::shifts)
		)
		, count(
			run.pairing_count * run.image_count * columns.count * shifts
		)
	{
	}

	/// A unit of slots of the run, a kept column the run touches and a
	/// kept shift.
	__device__ std::int64_t get_unit(
		const slice_matching_device_run &run,
		std::int64_t pairing_slot,
		std::int64_t image_slot,
		std::int64_t kept_column,
		std::int64_t kept_shift
	) const noexcept
	{
		return (
			(pairing_slot * run.image_count + image_slot) * columns.count +
			kept_column - columns.first
		) * shifts + kept_shift;
	}
};

/**
 * A thread per unit of a run and sample: what the hypotheses of the unit
 * add at the sample, to the cross term and to the power, each in double
 * and in the order of the columns.
 *
 * For each reduced column, the factors of its live shifts are summed
 * first, in T and in the order of the shifts, each times its weight, as
 * the CPU's shift_phases::sum_factors does: F = sum of w p. The column
 * then adds Re(conj(S) Q F), and w(k) |S|^2 times the sum of its weights
 * in double. A column without a live shift is not read. A sample past the
 * last shell of the image adds nothing.
 */
template <typename T>
__global__ void __launch_bounds__(element_block_size) terms_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run
)
{
	const shell_units units(operands, run);
	const auto samples =
		static_cast<std::int64_t>(operands.padded_sample_count);
	const auto index = get_thread_element();
	if (index >= units.count * samples)
	{
		return;
	}

	auto unit = index / samples;
	const auto k = static_cast<std::int32_t>(index % samples);
	const auto kept_shift = unit % units.shifts;
	unit /= units.shifts;
	const auto kept_column = units.columns.first + unit % units.columns.count;
	unit /= units.columns.count;
	const auto image_slot = unit % run.image_count;
	const auto pairing_slot = unit / run.image_count;

	auto *term = reinterpret_cast<double2*>(run.terms) + index;
	const auto slot = get_image_slot(run, pairing_slot, image_slot);
	if (k >= run.row_ends[slot])
	{
		*term = make_double2(0.0, 0.0);
		return;
	}

	const auto n = operands.slice_extent;
	const auto h = n / 2 + 1;
	const auto sample = operands.samples[k];
	const auto x_index = 2 * static_cast<std::int64_t>(sample.k_x);
	const auto k_y = sample.k_y < 0 ? sample.k_y + n : sample.k_y;
	const auto y_index = 2 * static_cast<std::int64_t>(k_y);
	const auto *q = reinterpret_cast<const T*>(run.row_samples) +
		2 * (slot * samples + k);
	const auto q_real = q[0];
	const auto q_imaginary = q[1];
	const auto weight =
		reinterpret_cast<const T*>(run.row_weights)[slot * samples + k];

	const auto shift_count = count_of(operands, slice_matching_group::shifts);
	const auto reduced_shifts =
		reduced_count_of(operands, slice_matching_group::shifts);
	const auto *pairing_row = get_row(
		operands,
		slice_matching_group::pairing,
		run.first_pairing + pairing_slot
	);
	const auto *image_row = get_row(
		operands, slice_matching_group::images, run.first_image + image_slot
	);
	const auto columns = clip_reduced(
		kept_column,
		reduced_count_of(operands, slice_matching_group::columns),
		run.first_column,
		run.column_count
	);
	const auto column_step =
		mark_step_of(operands, slice_matching_group::columns);

	T factor_real = T(0);
	T factor_imaginary = T(0);
	double weights = 0.0;
	bool live = false;
	double cross = 0.0;
	double power = 0.0;
	const auto column_end = columns.first + columns.count;
	for (auto column = columns.first; column < column_end; ++column)
	{
		const auto *column_row =
			get_row(operands, slice_matching_group::columns, column);
		if (column == columns.first || column % column_step == 0)
		{
			// The weights of the shifts may differ from those of the
			// column before.
			factor_real = T(0);
			factor_imaginary = T(0);
			weights = 0.0;
			live = false;
			for (std::int64_t r = 0; r < reduced_shifts; ++r)
			{
				const auto shift = kept_shift * reduced_shifts + r;
				const auto mark = get_mark<T>(
					operands,
					pairing_row,
					column_row,
					image_row,
					get_row(operands, slice_matching_group::shifts, shift)
				);
				if (!is_live_mark(operands, mark))
				{
					continue;
				}
				live = true;
				weights += static_cast<double>(mark);
				const auto table = operands.row_phases != 0
					? slot * shift_count + shift
					: shift;
				const auto *x = reinterpret_cast<const T*>(run.phases) +
					2 * (table * (h + n));
				const auto *y = x + 2 * h;
				const auto y_real = mark * y[y_index];
				const auto y_imaginary = mark * y[y_index + 1];
				factor_real +=
					y_real * x[x_index] - y_imaginary * x[x_index + 1];
				factor_imaginary +=
					y_real * x[x_index + 1] + y_imaginary * x[x_index];
			}
		}
		if (!live)
		{
			continue;
		}

		const auto *s = reinterpret_cast<const T*>(run.slices) +
			2 * (
				get_slice_slot(run, pairing_slot, column - run.first_column) *
				samples + k
			);
		const auto s_real = s[0];
		const auto s_imaginary = s[1];
		// conj(S) Q, and then its product with F.
		const auto real = s_real * q_real + s_imaginary * q_imaginary;
		const auto imaginary = s_real * q_imaginary - s_imaginary * q_real;
		cross += static_cast<double>(
			real * factor_real - imaginary * factor_imaginary
		);
		power += static_cast<double>(
			weight * (s_real * s_real + s_imaginary * s_imaginary)
		) * weights;
	}
	*term = make_double2(cross, power);
}

/// The sums of the terms of a unit over the samples of a shell, in order.
__device__ inline double2 sum_shell(
	const slice_matching_operands &operands,
	const slice_matching_device_run &run,
	std::int64_t unit,
	std::int32_t shell
) noexcept
{
	const auto first = shell == 0 ? 0 : operands.shell_ends[shell - 1];
	const auto end = operands.shell_ends[shell];
	const auto *terms = reinterpret_cast<const double2*>(run.terms) +
		unit * operands.padded_sample_count;
	double cross = 0.0;
	double power = 0.0;
	for (auto k = first; k < end; ++k)
	{
		const auto term = terms[k];
		cross += term.x;
		power += term.y;
	}
	return make_double2(cross, power);
}

/// A thread per unit of a run and shell: the sums of its terms over the
/// samples of the shell.
__global__ void __launch_bounds__(element_block_size) segments_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run
)
{
	const shell_units units(operands, run);
	const auto shells = shell_count_of(operands);
	const auto index = get_thread_element();
	if (index >= units.count * shells)
	{
		return;
	}

	const auto unit = index / shells;
	const auto shell = static_cast<std::int32_t>(index % shells);
	const auto sums = sum_shell(operands, run, unit, shell);
	auto *unit_shells = run.unit_shells + unit * 2 * shells;
	unit_shells[shell] = sums.x;
	unit_shells[shells + shell] = sums.y;
}

/// A value of an operand of the shells: that of a shell of an element.
template <typename Pointer>
__device__ inline Pointer at_shell(
	Pointer start,
	const device_core &core,
	std::int32_t shell
) noexcept
{
	return start + shell * core.get_stride(0);
}

/**
 * A thread per element of the outputs a run touches and shell: what the
 * units of the element add at the shell, its pairing and then its images
 * in order. Each unit adds its sums by shell, or, where it is the only
 * unit of its element, the sums of its terms.
 *
 * @tparam Folds Whether the units have their sums by shell.
 */
template <typename T, bool Folds>
__global__ void __launch_bounds__(element_block_size) fold_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run
)
{
	const shell_units units(operands, run);
	const auto pairings = get_kept_range(
		run.first_pairing,
		run.pairing_count,
		reduced_count_of(operands, slice_matching_group::pairing)
	);
	const auto images = get_kept_range(
		run.first_image,
		run.image_count,
		reduced_count_of(operands, slice_matching_group::images)
	);
	const auto shells = shell_count_of(operands);
	auto index = get_thread_element();
	if (
		index >= pairings.count * units.columns.count * images.count *
			units.shifts * shells
	)
	{
		return;
	}

	const auto shell = static_cast<std::int32_t>(index % shells);
	index /= shells;
	const auto kept_shift = index % units.shifts;
	index /= units.shifts;
	const auto kept_image = images.first + index % images.count;
	index /= images.count;
	const kept_element element(
		operands,
		pairings.first + index / units.columns.count,
		units.columns.first + index % units.columns.count,
		kept_image,
		kept_shift
	);

	const auto pairing_slots = clip_reduced(
		element.pairing,
		reduced_count_of(operands, slice_matching_group::pairing),
		run.first_pairing,
		run.pairing_count
	);
	const auto image_slots = clip_reduced(
		element.image,
		reduced_count_of(operands, slice_matching_group::images),
		run.first_image,
		run.image_count
	);
	double cross = 0.0;
	double power = 0.0;
	for (std::int64_t p = 0; p < pairing_slots.count; ++p)
	{
		for (std::int64_t i = 0; i < image_slots.count; ++i)
		{
			const auto unit = units.get_unit(
				run,
				pairing_slots.first + p - run.first_pairing,
				image_slots.first + i - run.first_image,
				element.column,
				element.shift
			);
			if (Folds)
			{
				const auto *unit_shells = run.unit_shells + unit * 2 * shells;
				cross += unit_shells[shell];
				power += unit_shells[shells + shell];
			}
			else
			{
				const auto sums = sum_shell(operands, run, unit, shell);
				cross += sums.x;
				power += sums.y;
			}
		}
	}

	const double added[slice_matching_max_outputs] = { cross, power };
	if (operands.accumulates != 0)
	{
		auto *sums = run.sums + element.index * 2 * shells + shell;
		sums[0] += added[0];
		sums[shells] += added[1];
		return;
	}
	const slice_matching_column accumulator_columns[] = {
		slice_matching_column::accumulator_0,
		slice_matching_column::accumulator_1
	};
	const slice_matching_column output_columns[] = {
		slice_matching_column::output_0,
		slice_matching_column::output_1
	};
	for (int output = 0; output < 2; ++output)
	{
		const auto *accumulator = at_shell(
			operands.accumulators[output] +
				element.offset_of(accumulator_columns[output]),
			operands.accumulator_cores[output],
			shell
		);
		auto *to = at_shell(
			operands.outputs[output] +
				element.offset_of(output_columns[output]),
			operands.output_cores[output],
			shell
		);
		*reinterpret_cast<T*>(to) = static_cast<T>(
			static_cast<double>(*reinterpret_cast<const T*>(accumulator)) +
			added[output]
		);
	}
}

/// A thread per element of the outputs and shell: its outputs from its
/// sums across the runs.
template <typename T>
__global__ void __launch_bounds__(element_block_size) finish_kernel(
	const slice_matching_operands operands,
	const double *const sums
)
{
	const auto kept = [&] (slice_matching_group group)
	{
		return count_of(operands, group) / reduced_count_of(operands, group);
	};
	const auto shells = shell_count_of(operands);
	const auto shift_count = kept(slice_matching_group::shifts);
	const auto image_count = kept(slice_matching_group::images);
	const auto column_count = kept(slice_matching_group::columns);
	auto index = get_thread_element();
	if (
		index >= kept(slice_matching_group::pairing) * column_count *
			image_count * shift_count * shells
	)
	{
		return;
	}

	const auto shell = static_cast<std::int32_t>(index % shells);
	index /= shells;
	const auto shift = index % shift_count;
	index /= shift_count;
	const auto image = index % image_count;
	index /= image_count;
	const kept_element element(
		operands, index / column_count, index % column_count, image, shift
	);
	const auto *added = sums + element.index * 2 * shells + shell;
	const slice_matching_column accumulator_columns[] = {
		slice_matching_column::accumulator_0,
		slice_matching_column::accumulator_1
	};
	const slice_matching_column output_columns[] = {
		slice_matching_column::output_0,
		slice_matching_column::output_1
	};
	for (int output = 0; output < 2; ++output)
	{
		const auto *accumulator = at_shell(
			operands.accumulators[output] +
				element.offset_of(accumulator_columns[output]),
			operands.accumulator_cores[output],
			shell
		);
		auto *to = at_shell(
			operands.outputs[output] +
				element.offset_of(output_columns[output]),
			operands.output_cores[output],
			shell
		);
		*reinterpret_cast<T*>(to) = static_cast<T>(
			static_cast<double>(*reinterpret_cast<const T*>(accumulator)) +
			added[output * shells]
		);
	}
}

/// The units of a run, worked out on the host as shell_units does.
std::int64_t count_units(
	const slice_matching_operands &operands,
	const slice_matching_device_run &run
)
{
	const auto reduced = [&operands] (slice_matching_group group)
	{
		return operands.reduced_counts[static_cast<int>(group)];
	};
	const auto reduced_columns = reduced(slice_matching_group::columns);
	const auto kept_columns =
		(run.first_column + run.column_count - 1) / reduced_columns -
		run.first_column / reduced_columns + 1;
	const auto kept_shifts =
		operands.counts[static_cast<int>(slice_matching_group::shifts)] /
		reduced(slice_matching_group::shifts);
	return run.pairing_count * run.image_count * kept_columns * kept_shifts;
}

/// The kept elements of a group that a range of its elements touches.
std::int64_t count_touched(
	std::int64_t first,
	std::int64_t count,
	std::int64_t reduced_count
)
{
	return (first + count - 1) / reduced_count - first / reduced_count + 1;
}

/// What the hypotheses of a run add to their shells: the terms, then the
/// sums of each unit by shell where an element has several, and the fold.
template <typename T>
void launch_run(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run
)
{
	const auto reduced = [&operands] (slice_matching_group group)
	{
		return operands.reduced_counts[static_cast<int>(group)];
	};
	const auto shells =
		static_cast<std::int64_t>(operands.slice_extent / 2 + 1);
	const auto units = count_units(operands, run);
	terms_kernel<T>
		<<<
			count_element_blocks(profile, units * operands.padded_sample_count),
			element_block_size,
			0,
			stream
		>>>(operands, run);
	REXLIB_CUDA_CHECK( cudaGetLastError() );

	const auto elements =
		count_touched(
			run.first_pairing,
			run.pairing_count,
			reduced(slice_matching_group::pairing)
		) *
		count_touched(
			run.first_column,
			run.column_count,
			reduced(slice_matching_group::columns)
		) *
		count_touched(
			run.first_image,
			run.image_count,
			reduced(slice_matching_group::images)
		) *
		(
			operands.counts[static_cast<int>(slice_matching_group::shifts)] /
			reduced(slice_matching_group::shifts)
		);
	const auto fold_blocks = count_element_blocks(profile, elements * shells);
	if (
		!folds_shell_units(
			reduced(slice_matching_group::pairing),
			reduced(slice_matching_group::images)
		)
	)
	{
		fold_kernel<T, false>
			<<<fold_blocks, element_block_size, 0, stream>>>(operands, run);
		REXLIB_CUDA_CHECK( cudaGetLastError() );
		return;
	}

	segments_kernel
		<<<
			count_element_blocks(profile, units * shells),
			element_block_size,
			0,
			stream
		>>>(operands, run);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
	fold_kernel<T, true>
		<<<fold_blocks, element_block_size, 0, stream>>>(operands, run);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

template <typename T>
void launch_finish(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run
)
{
	std::int64_t element_count = operands.slice_extent / 2 + 1;
	for (int group = 0; group < 4; ++group)
	{
		element_count *=
			operands.counts[group] / operands.reduced_counts[group];
	}
	finish_kernel<T>
		<<<
			count_element_blocks(profile, element_count),
			element_block_size,
			0,
			stream
		>>>(operands, run.sums);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

template <typename T>
constexpr slice_matching_statistic_stages make_stages() noexcept
{
	return {
		{
			make_span(shell_tiles.data(), shell_tiles.size()),
			true,
			&measure_shell_scratch
		},
		&launch_run<T>,
		&launch_finish<T>
	};
}

} // anonymous namespace

const slice_matching_statistic_stages* slice_shell_statistic::find(
	numerical_type real_type
) noexcept
{
	static constexpr slice_matching_statistic_stages single =
		make_stages<float>();
	static constexpr slice_matching_statistic_stages wide =
		make_stages<double>();
	switch (real_type)
	{
	case numerical_type::float32:
		return &single;
	case numerical_type::float64:
		return &wide;
	default:
		return nullptr;
	}
}

} // namespace cuda
} // namespace rexlib
