// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "half_spectrum_radial_average_launchers.hpp"

#include "../../../config.hpp"
#include "../../../hardware/error.hpp"
#include "../../../loops/elementwise_launch.hpp"
#include "../../../loops/reduction_launch.hpp"
#include "../../../numerical/element_types.hpp"
#include "../../../numerical/load_store.hpp"

#include <rexlib/backends/portable/numerical/floor_square_root.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/type_rule/type_rule_operand_types.hpp>
#include <rexlib/core/operation/type_rule/type_rule_pivots_in_domain.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Walks the elements of one shell of one batch element in the order
 * of the CPU, slab by slab, and sums them as the CPU does.
 *
 * Within a slab the rows come in order, and within a row the columns of
 * the shell, a run that `half_spectrum_frequencies::get_shell_columns`
 * gives. Rows whose frequencies do not reach the shell are skipped whole:
 * those whose squared frequency along the leading axes exceeds the largest
 * squared radius of the shell.
 *
 * @tparam Tally What is summed: `Tally()(sum, multiplicity, element)`
 * returns the sum with an element added to it as many times as frequencies
 * it stands for, with the CPU's roundings.
 * @tparam Storage The type the elements are stored as.
 * @tparam Rank The number of core axes of the half spectrum, 2 or 3.
 */
template <typename Tally, typename Storage, std::size_t Rank>
class half_spectrum_shell_walk
{
public:
	__device__ half_spectrum_shell_walk(
		const half_spectrum_radial_average_geometry &geometry,
		const char *spectrum,
		std::uint64_t shell
	) noexcept
		: m_geometry(geometry)
		, m_spectrum(spectrum)
		, m_shell(shell)
		, m_highest(shell * (shell + 1))
		, m_extent(geometry.frequencies.get_extent())
		, m_count(0)
	{
	}

	/// Sum the elements of the shell within a slab, from +0.0.
	__device__ double sum_slab(std::uint64_t slab) noexcept
	{
		double sum = 0.0;
		const auto first = m_geometry.slabs.get_first_row(slab);
		const auto end = m_geometry.slabs.get_end_row(slab);
		if constexpr (Rank == 2)
		{
			sum_rows(sum, 0, 0, first, end);
		}
		else
		{
			// A row of a volume is a plane and a row of the plane.
			for (auto plane = first / m_extent;
				plane * m_extent < end;
				++plane)
			{
				const auto plane_first = plane * m_extent;
				const auto lead =
					m_geometry.frequencies.square_frequency(plane);
				if (lead > m_highest)
				{
					continue;
				}
				sum_rows(
					sum,
					lead,
					static_cast<std::int64_t>(plane) *
						m_geometry.spectrum_strides[0],
					first > plane_first ? first - plane_first : 0,
					end - plane_first < m_extent
						? end - plane_first
						: m_extent
				);
			}
		}
		return sum;
	}

	/// Get the number of frequencies the elements summed so far stand for.
	__device__ std::uint64_t get_count() const noexcept
	{
		return m_count;
	}

private:
	static constexpr std::size_t row_axis = Rank - 2;
	static constexpr std::size_t column_axis = Rank - 1;

	/// Sum the rows [first, end) of a plane whose squared frequency along
	/// the axes before the rows is @p lead.
	__device__ void sum_rows(
		double &sum,
		std::uint64_t lead,
		std::int64_t offset,
		std::uint64_t first,
		std::uint64_t end
	) noexcept
	{
		// The rows that reach the shell: a magnitude of their frequency of
		// at most `reach`, the first rows of the axis and the last.
		const auto reach = portable::floor_square_root(m_highest - lead);
		const auto first_negative = (m_extent + 1) / 2;
		const auto positive_end = reach + 1 < first_negative
			? reach + 1
			: first_negative;
		for (auto row = first; row < end && row < positive_end; ++row)
		{
			sum_row(sum, lead, offset, row);
		}

		const auto negative_first = reach < m_extent - first_negative
			? m_extent - reach
			: first_negative;
		for (auto row = first > negative_first ? first : negative_first;
			row < end;
			++row)
		{
			sum_row(sum, lead, offset, row);
		}
	}

	/// Sum the run of the shell in one row.
	__device__ void sum_row(
		double &sum,
		std::uint64_t lead,
		std::int64_t offset,
		std::uint64_t row
	) noexcept
	{
		const auto run = m_geometry.frequencies.get_shell_columns(
			m_shell,
			lead + m_geometry.frequencies.square_frequency(row)
		);
		if (run.first >= run.end)
		{
			return;
		}

		const auto column_stride = m_geometry.spectrum_strides[column_axis];
		const char *const values = m_spectrum + offset +
			static_cast<std::int64_t>(row) *
				m_geometry.spectrum_strides[row_axis];
		for (auto column = run.first; column < run.end; ++column)
		{
			const auto element = load(
				reinterpret_cast<const Storage*>(
					values + static_cast<std::int64_t>(column) * column_stride
				)
			);
			const bool own_opposite = column == 0 || 2 * column == m_extent;
			sum = Tally()(sum, own_opposite ? 1.0 : 2.0, element);
		}

		m_count += m_geometry.frequencies.count_frequencies(run);
	}

	// A copy of the kernel's parameter.
	half_spectrum_radial_average_geometry m_geometry;
	const char *m_spectrum;
	std::uint64_t m_shell;
	std::uint64_t m_highest;
	std::uint64_t m_extent;
	std::uint64_t m_count;
};

/// Store the mean of a shell, in the storage type, as the CPU does.
template <typename Storage>
__device__ inline void store_mean(
	char *average,
	double sum,
	std::uint64_t count
) noexcept
{
	const auto mean = __ddiv_rn(sum, static_cast<double>(count));
	store(reinterpret_cast<Storage*>(average), static_cast<Storage>(mean));
}

/**
 * @brief Sum every slab of a group of batch elements into scratch: a
 * thread for each batch element, slab and shell, the shell fastest.
 */
template <typename Tally, typename Storage, std::size_t Rank>
__global__ void __launch_bounds__(REXLIB_CUDA_BLOCK_SIZE)
half_spectrum_slab_sum_kernel(
	flat_layout<2> layout,
	half_spectrum_radial_average_geometry geometry,
	std::uint64_t first_batch,
	std::uint64_t batch_count,
	half_spectrum_shell_partial *partials,
	const char *spectrum
)
{
	const std::uint64_t shell_count = geometry.frequencies.get_shell_count();
	const auto slab_count = geometry.slabs.get_slab_count();
	const auto units = batch_count * slab_count * shell_count;
	const auto stride = get_grid_stride();
	for (auto unit = get_grid_stride_start(); unit < units; unit += stride)
	{
		const auto shell = unit % shell_count;
		const auto rest = unit / shell_count;
		const auto slab = rest % slab_count;
		const auto batch = first_batch + rest / slab_count;
		const auto offsets = locate(layout, batch);

		half_spectrum_shell_walk<Tally, Storage, Rank> walk(
			geometry,
			spectrum + offsets[1],
			shell
		);
		const auto sum = walk.sum_slab(slab);
		partials[unit] = half_spectrum_shell_partial{sum, walk.get_count()};
	}
}

/**
 * @brief Add the slabs of a group of batch elements in order and store the
 * means: a thread for each batch element and shell, the shell fastest.
 */
template <typename Storage>
__global__ void __launch_bounds__(REXLIB_CUDA_BLOCK_SIZE)
half_spectrum_slab_fold_kernel(
	flat_layout<2> layout,
	half_spectrum_radial_average_geometry geometry,
	std::uint64_t first_batch,
	std::uint64_t batch_count,
	char *average,
	const half_spectrum_shell_partial *partials
)
{
	const std::uint64_t shell_count = geometry.frequencies.get_shell_count();
	const auto slab_count = geometry.slabs.get_slab_count();
	const auto units = batch_count * shell_count;
	const auto stride = get_grid_stride();
	for (auto unit = get_grid_stride_start(); unit < units; unit += stride)
	{
		const auto shell = unit % shell_count;
		const auto local_batch = unit / shell_count;
		const auto *const slabs =
			partials + local_batch * slab_count * shell_count + shell;

		auto sum = slabs[0].sum;
		auto count = slabs[0].count;
		for (std::uint64_t slab = 1; slab < slab_count; ++slab)
		{
			sum = __dadd_rn(sum, slabs[slab * shell_count].sum);
			count += slabs[slab * shell_count].count;
		}

		const auto offsets = locate(layout, first_batch + local_batch);
		store_mean<Storage>(
			average + offsets[0] +
				static_cast<std::int64_t>(shell) * geometry.average_stride,
			sum,
			count
		);
	}
}

template <typename Tally, typename Storage, std::size_t Rank>
void launch_half_spectrum_slab_sum(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<2> &layout,
	const half_spectrum_radial_average_geometry &spectrum_geometry,
	std::uint64_t first_batch,
	std::uint64_t batch_count,
	void *partials,
	const void *spectrum
)
{
	if (geometry.grid_size == 0)
	{
		return;
	}
	half_spectrum_slab_sum_kernel<Tally, Storage, Rank><<<
		geometry.grid_size,
		geometry.block_size,
		0,
		stream
	>>>(
		layout,
		spectrum_geometry,
		first_batch,
		batch_count,
		static_cast<half_spectrum_shell_partial*>(partials),
		static_cast<const char*>(spectrum)
	);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

template <typename Storage>
void launch_half_spectrum_slab_fold(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<2> &layout,
	const half_spectrum_radial_average_geometry &spectrum_geometry,
	std::uint64_t first_batch,
	std::uint64_t batch_count,
	void *average,
	const void *partials
)
{
	if (geometry.grid_size == 0)
	{
		return;
	}
	half_spectrum_slab_fold_kernel<Storage><<<
		geometry.grid_size,
		geometry.block_size,
		0,
		stream
	>>>(
		layout,
		spectrum_geometry,
		first_batch,
		batch_count,
		static_cast<char*>(average),
		static_cast<const half_spectrum_shell_partial*>(partials)
	);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

/// Get the launches of a radial average of elements of type In, into
/// averages of type Out.
template <typename Tally, std::size_t Rank, typename Out, typename In>
constexpr half_spectrum_radial_average_launcher
get_half_spectrum_radial_average_launcher(
	type_list<Out> /*output_element_types*/,
	type_list<In> /*input_element_types*/
) noexcept
{
	return half_spectrum_radial_average_launcher{
		&launch_half_spectrum_slab_sum<
			Tally,
			storage_type_t<numerical_type_of<In>::value>,
			Rank
		>,
		&launch_half_spectrum_slab_fold<
			storage_type_t<numerical_type_of<Out>::value>
		>
	};
}

template <typename Rule, typename Tally, std::size_t Rank, typename Pivot>
constexpr half_spectrum_radial_average_launcher
make_half_spectrum_radial_average_launcher(
	std::true_type /*admitted*/
) noexcept
{
	return get_half_spectrum_radial_average_launcher<Tally, Rank>(
		type_rule_operand_types_t<
			typename Rule::output_slot_list_type,
			type_list<Pivot>
		>(),
		type_rule_operand_types_t<
			typename Rule::input_slot_list_type,
			type_list<Pivot>
		>()
	);
}

template <typename Rule, typename Tally, std::size_t Rank, typename Pivot>
constexpr half_spectrum_radial_average_launcher
make_half_spectrum_radial_average_launcher(
	std::false_type /*admitted*/
) noexcept
{
	return half_spectrum_radial_average_launcher{nullptr, nullptr};
}

template <
	typename Rule,
	typename Tally,
	std::size_t Rank,
	std::size_t... Types
>
constexpr half_spectrum_radial_average_launch_table
make_half_spectrum_radial_average_launch_table(
	std::index_sequence<Types...> /*types*/
) noexcept
{
	return {{
		make_half_spectrum_radial_average_launcher<
			Rule,
			Tally,
			Rank,
			typename native_type_of<static_cast<numerical_type>(Types)>::type
		>(
			std::integral_constant<
				bool,
				type_rule_pivots_in_domain<
					typename Rule::pivot_list_type,
					type_list<
						typename native_type_of<
							static_cast<numerical_type>(Types)
						>::type
					>
				>::value
			>()
		)...
	}};
}

template <typename Op, typename Tally, std::size_t Rank>
const typename half_spectrum_radial_average_launchers<
	Op,
	Tally,
	Rank
>::table_type&
half_spectrum_radial_average_launchers<Op, Tally, Rank>::get() noexcept
{
	static_assert(
		Op::type_rule_type::pivot_count == 1,
		"The type rule of the operation must have one pivot."
	);
	static_assert(
		Rank == 2 || Rank == 3,
		"A half spectrum has two or three core axes."
	);

	static constexpr table_type table =
		make_half_spectrum_radial_average_launch_table<
			typename Op::type_rule_type,
			Tally,
			Rank
		>(
			std::make_index_sequence<
				static_cast<std::size_t>(numerical_type::count)
			>()
		);
	return table;
}

} // namespace cuda
} // namespace rexlib
