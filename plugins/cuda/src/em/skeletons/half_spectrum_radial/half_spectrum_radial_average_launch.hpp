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
 * The elements at one position of several half spectra are taken together.
 *
 * Within a slab the rows come in order, and within a row the columns of
 * the shell, a run that `half_spectrum_frequencies::get_shell_columns`
 * gives. Rows whose frequencies do not reach the shell are skipped whole:
 * those whose squared frequency along the leading axes exceeds the largest
 * squared radius of the shell.
 *
 * @tparam Tally What is summed: `Tally()(sum, multiplicity, elements...)`
 * returns the sum, a `Tally::sum_type`, with an element of each half
 * spectrum added to it as many times as frequencies they stand for, with
 * the CPU's roundings.
 * @tparam Rank The number of core axes of the half spectra, 2 or 3.
 * @tparam Storages The type the elements of each half spectrum are stored
 * as.
 */
template <typename Tally, std::size_t Rank, typename... Storages>
class half_spectrum_shell_walk
{
public:
	static constexpr std::size_t input_count = sizeof...(Storages);
	using sum_type = typename Tally::sum_type;

	__device__ half_spectrum_shell_walk(
		const half_spectrum_radial_average_geometry<input_count> &geometry,
		const std::array<const char*, input_count> &spectra,
		std::uint64_t shell
	) noexcept
		: m_geometry(geometry)
		, m_spectra(spectra)
		, m_shell(shell)
		, m_highest(shell * (shell + 1))
		, m_extent(geometry.frequencies.get_extent())
		, m_count(0)
	{
	}

	/// Sum the elements of the shell within a slab, from sums of +0.0.
	__device__ sum_type sum_slab(std::uint64_t slab) noexcept
	{
		sum_type sum = {};
		const auto first = m_geometry.slabs.get_first_row(slab);
		const auto end = m_geometry.slabs.get_end_row(slab);
		if constexpr (Rank == 2)
		{
			sum_rows(sum, 0, offset_list{}, first, end);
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
				offset_list offsets;
				for (std::size_t input = 0; input < input_count; ++input)
				{
					offsets[input] = static_cast<std::int64_t>(plane) *
						m_geometry.spectrum_strides[input][0];
				}
				sum_rows(
					sum,
					lead,
					offsets,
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
	/// The distance in bytes from the start of each half spectrum.
	using offset_list = std::array<std::int64_t, input_count>;

	static constexpr std::size_t row_axis = Rank - 2;
	static constexpr std::size_t column_axis = Rank - 1;

	/// Sum the rows [first, end) of a plane whose squared frequency along
	/// the axes before the rows is @p lead.
	__device__ void sum_rows(
		sum_type &sum,
		std::uint64_t lead,
		const offset_list &offsets,
		std::uint64_t first,
		std::uint64_t end
	) noexcept
	{
		const std::index_sequence_for<Storages...> inputs;

		// The rows that reach the shell: a magnitude of their frequency of
		// at most `reach`, the first rows of the axis and the last.
		const auto reach = portable::floor_square_root(m_highest - lead);
		const auto first_negative = (m_extent + 1) / 2;
		const auto positive_end = reach + 1 < first_negative
			? reach + 1
			: first_negative;
		for (auto row = first; row < end && row < positive_end; ++row)
		{
			sum_row(sum, lead, offsets, row, inputs);
		}

		const auto negative_first = reach < m_extent - first_negative
			? m_extent - reach
			: first_negative;
		for (auto row = first > negative_first ? first : negative_first;
			row < end;
			++row)
		{
			sum_row(sum, lead, offsets, row, inputs);
		}
	}

	/// Sum the run of the shell in one row.
	template <std::size_t... Is>
	__device__ void sum_row(
		sum_type &sum,
		std::uint64_t lead,
		const offset_list &offsets,
		std::uint64_t row,
		std::index_sequence<Is...> /*inputs*/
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

		const offset_list column_strides = {{
			m_geometry.spectrum_strides[Is][column_axis]...
		}};
		const std::array<const char*, input_count> values = {{
			(
				m_spectra[Is] + offsets[Is] +
				static_cast<std::int64_t>(row) *
					m_geometry.spectrum_strides[Is][row_axis]
			)...
		}};
		for (auto column = run.first; column < run.end; ++column)
		{
			sum = add_elements(
				sum,
				column,
				load(
					reinterpret_cast<const Storages*>(
						values[Is] +
							static_cast<std::int64_t>(column) *
								column_strides[Is]
					)
				)...
			);
		}

		m_count += m_geometry.frequencies.count_frequencies(run);
	}

	/// Get the sum with the elements of one column added to it.
	template <typename... Elements>
	__device__ sum_type add_elements(
		const sum_type &sum,
		std::uint64_t column,
		const Elements &...elements
	) const noexcept
	{
		const bool own_opposite = column == 0 || 2 * column == m_extent;
		return Tally()(sum, own_opposite ? 1.0 : 2.0, elements...);
	}

	// A copy of the kernel's parameter.
	half_spectrum_radial_average_geometry<input_count> m_geometry;
	std::array<const char*, input_count> m_spectra;
	std::uint64_t m_shell;
	std::uint64_t m_highest;
	std::uint64_t m_extent;
	std::uint64_t m_count;
};

/**
 * @brief Sum every slab of a group of batch elements into scratch: a
 * thread for each batch element, slab and shell, the shell fastest.
 */
template <typename Tally, std::size_t Rank, typename... Storages>
__global__ void __launch_bounds__(REXLIB_CUDA_BLOCK_SIZE)
half_spectrum_slab_sum_kernel(
	flat_layout<sizeof...(Storages) + 1> layout,
	half_spectrum_radial_average_geometry<sizeof...(Storages)> geometry,
	std::uint64_t first_batch,
	std::uint64_t batch_count,
	half_spectrum_shell_partial<typename Tally::sum_type> *partials,
	const Storages *...spectra
)
{
	using walk_type = half_spectrum_shell_walk<Tally, Rank, Storages...>;
	using partial_type =
		half_spectrum_shell_partial<typename Tally::sum_type>;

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

		std::array<const char*, sizeof...(Storages)> elements = {{
			reinterpret_cast<const char*>(spectra)...
		}};
		for (std::size_t input = 0; input < sizeof...(Storages); ++input)
		{
			elements[input] += offsets[input + 1];
		}

		walk_type walk(geometry, elements, shell);
		const auto sum = walk.sum_slab(slab);
		partials[unit] = partial_type{sum, walk.get_count()};
	}
}

/**
 * @brief Add the slabs of a group of batch elements in order and store what
 * the tally makes of each shell: a thread for each batch element and shell,
 * the shell fastest.
 *
 * @tparam Tally As @ref half_spectrum_shell_walk takes it, with
 * `merge(first, second)`, the sum of two parts of a shell, and
 * `finalize(sum, count)`, the value of a shell in double precision, both
 * with the CPU's roundings.
 * @tparam Storage The type the averages are stored as.
 * @tparam Inputs Number of half spectra.
 */
template <typename Tally, typename Storage, std::size_t Inputs>
__global__ void __launch_bounds__(REXLIB_CUDA_BLOCK_SIZE)
half_spectrum_slab_fold_kernel(
	flat_layout<Inputs + 1> layout,
	half_spectrum_radial_average_geometry<Inputs> geometry,
	std::uint64_t first_batch,
	std::uint64_t batch_count,
	char *average,
	const half_spectrum_shell_partial<typename Tally::sum_type> *partials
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
			sum = Tally().merge(sum, slabs[slab * shell_count].sum);
			count += slabs[slab * shell_count].count;
		}

		const auto offsets = locate(layout, first_batch + local_batch);
		store(
			reinterpret_cast<Storage*>(
				average + offsets[0] +
					static_cast<std::int64_t>(shell) * geometry.average_stride
			),
			static_cast<Storage>(Tally().finalize(sum, count))
		);
	}
}

/// Launch the sums of the slabs with the start of each half spectrum as an
/// argument of its own.
template <
	typename Tally,
	std::size_t Rank,
	typename... Storages,
	std::size_t... Is
>
void launch_half_spectrum_slab_sum_of(
	std::index_sequence<Is...> /*inputs*/,
	type_list<Storages...> /*storages*/,
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<sizeof...(Storages) + 1> &layout,
	const half_spectrum_radial_average_geometry<sizeof...(Storages)>
		&spectrum_geometry,
	std::uint64_t first_batch,
	std::uint64_t batch_count,
	void *partials,
	const std::array<const void*, sizeof...(Storages)> &spectra
)
{
	half_spectrum_slab_sum_kernel<Tally, Rank, Storages...><<<
		geometry.grid_size,
		geometry.block_size,
		0,
		stream
	>>>(
		layout,
		spectrum_geometry,
		first_batch,
		batch_count,
		static_cast<
			half_spectrum_shell_partial<typename Tally::sum_type>*
		>(partials),
		static_cast<const Storages*>(spectra[Is])...
	);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

template <typename Tally, std::size_t Rank, typename... Storages>
void launch_half_spectrum_slab_sum(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<sizeof...(Storages) + 1> &layout,
	const half_spectrum_radial_average_geometry<sizeof...(Storages)>
		&spectrum_geometry,
	std::uint64_t first_batch,
	std::uint64_t batch_count,
	void *partials,
	const std::array<const void*, sizeof...(Storages)> &spectra
)
{
	if (geometry.grid_size == 0)
	{
		return;
	}
	launch_half_spectrum_slab_sum_of<Tally, Rank>(
		std::index_sequence_for<Storages...>(),
		type_list<Storages...>(),
		stream,
		geometry,
		layout,
		spectrum_geometry,
		first_batch,
		batch_count,
		partials,
		spectra
	);
}

template <typename Tally, typename Storage, std::size_t Inputs>
void launch_half_spectrum_slab_fold(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<Inputs + 1> &layout,
	const half_spectrum_radial_average_geometry<Inputs> &spectrum_geometry,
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
	half_spectrum_slab_fold_kernel<Tally, Storage, Inputs><<<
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
		static_cast<
			const half_spectrum_shell_partial<typename Tally::sum_type>*
		>(partials)
	);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

/// Get the launches of a radial average of half spectra of types Ins, into
/// averages of type Out.
template <typename Tally, std::size_t Rank, typename Out, typename... Ins>
constexpr half_spectrum_radial_average_launcher<sizeof...(Ins)>
get_half_spectrum_radial_average_launcher(
	type_list<Out> /*output_element_types*/,
	type_list<Ins...> /*input_element_types*/
) noexcept
{
	using partial_type =
		half_spectrum_shell_partial<typename Tally::sum_type>;
	static_assert(
		alignof(partial_type) <= REXLIB_CUDA_COALESCE_ALIGN_BYTES,
		"The scratch is aligned to less than the sums of a shell need."
	);

	return half_spectrum_radial_average_launcher<sizeof...(Ins)>{
		sizeof(partial_type),
		&launch_half_spectrum_slab_sum<
			Tally,
			Rank,
			storage_type_t<numerical_type_of<Ins>::value>...
		>,
		&launch_half_spectrum_slab_fold<
			Tally,
			storage_type_t<numerical_type_of<Out>::value>,
			sizeof...(Ins)
		>
	};
}

template <typename Rule, typename Tally, std::size_t Rank, typename Pivot>
constexpr half_spectrum_radial_average_launcher<Rule::input_count>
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
constexpr half_spectrum_radial_average_launcher<Rule::input_count>
make_half_spectrum_radial_average_launcher(
	std::false_type /*admitted*/
) noexcept
{
	return half_spectrum_radial_average_launcher<Rule::input_count>{
		0,
		nullptr,
		nullptr
	};
}

template <
	typename Rule,
	typename Tally,
	std::size_t Rank,
	std::size_t... Types
>
constexpr half_spectrum_radial_average_launch_table<Rule::input_count>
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
