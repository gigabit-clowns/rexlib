// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_radial_average_kernel.hpp"

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_shell_run.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/loops/parallel_grain.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <tuple>
#include <vector>

namespace rexlib
{
namespace cpu
{

template <typename Tally, typename Out, typename... Ins>
inline
half_spectrum_radial_average_kernel<Tally, Out, Ins...>::
half_spectrum_radial_average_kernel(
	const std::array<operand_core, sizeof...(Ins)> &spectrum_cores,
	std::ptrdiff_t average_stride
) noexcept
	: m_spectrum_cores(spectrum_cores)
	, m_average_stride(average_stride)
	, m_frequencies(spectrum_cores[0].get_extent(0))
	, m_row_count(count_rows(spectrum_cores[0]))
	, m_slabs(m_row_count)
{
}

template <typename Tally, typename Out, typename... Ins>
inline
void half_spectrum_radial_average_kernel<Tally, Out, Ins...>::operator()(
	const batched_core_layout_plan& /*plan*/,
	const loop_schedule &inner,
	Out *average,
	const Ins *...spectra
) const
{
	const Tally tally{};
	const auto shell_count = m_frequencies.get_shell_count();
	const auto slab_count = get_slab_count();
	std::vector<sum_type> sums(slab_count * shell_count);
	std::vector<std::uint64_t> counts(slab_count * shell_count);

	sum_slabs(
		std::index_sequence_for<Ins...>(),
		inner,
		sums.data(),
		counts.data(),
		spectra...
	);

	for (std::size_t slab = 1; slab < slab_count; ++slab)
	{
		const auto *slab_sums = sums.data() + slab * shell_count;
		const auto *slab_counts = counts.data() + slab * shell_count;
		for (std::size_t shell = 0; shell < shell_count; ++shell)
		{
			sums[shell] = tally.merge(sums[shell], slab_sums[shell]);
			counts[shell] += slab_counts[shell];
		}
	}

	for (std::size_t shell = 0; shell < shell_count; ++shell)
	{
		const auto value = tally.finalize(sums[shell], counts[shell]);
		store(
			average + static_cast<std::ptrdiff_t>(shell) * m_average_stride,
			static_cast<Out>(value)
		);
	}
}

template <typename Tally, typename Out, typename... Ins>
inline
std::size_t half_spectrum_radial_average_kernel<Tally, Out, Ins...>::
get_element_cost() const noexcept
{
	return m_row_count * m_frequencies.get_shell_count();
}

template <typename Tally, typename Out, typename... Ins>
inline
std::size_t half_spectrum_radial_average_kernel<Tally, Out, Ins...>::
get_inner_count() const noexcept
{
	return m_row_count * m_frequencies.get_shell_count();
}

template <typename Tally, typename Out, typename... Ins>
inline
std::size_t half_spectrum_radial_average_kernel<Tally, Out, Ins...>::
get_slab_count() const noexcept
{
	return static_cast<std::size_t>(m_slabs.get_slab_count());
}

template <typename Tally, typename Out, typename... Ins>
inline
std::size_t half_spectrum_radial_average_kernel<Tally, Out, Ins...>::count_rows(
	const operand_core &spectrum_core
) noexcept
{
	std::size_t count = 1;
	for (std::size_t axis = 0; axis + 1 < spectrum_core.get_rank(); ++axis)
	{
		count *= spectrum_core.get_extent(axis);
	}

	return count;
}

template <typename Tally, typename Out, typename... Ins>
template <std::size_t... Indices>
inline
void half_spectrum_radial_average_kernel<Tally, Out, Ins...>::sum_slabs(
	std::index_sequence<Indices...> indices,
	const loop_schedule &inner,
	sum_type *sums,
	std::uint64_t *counts,
	const Ins *...spectra
) const
{
	const auto shell_count = m_frequencies.get_shell_count();
	const auto slab_cost = m_slabs.get_rows_per_slab() * shell_count;
	const auto pointers = std::make_tuple(spectra...);
	inner.with_grain(grain_for_cost(slab_cost)).run(
		get_slab_count(),
		[this, indices, pointers, shell_count, sums, counts]
		(std::size_t begin, std::size_t end)
		{
			for (auto slab = begin; slab < end; ++slab)
			{
				this->sum_slab(
					indices,
					slab,
					sums + slab * shell_count,
					counts + slab * shell_count,
					std::get<Indices>(pointers)...
				);
			}
		}
	);
}

template <typename Tally, typename Out, typename... Ins>
template <std::size_t... Indices>
inline
void half_spectrum_radial_average_kernel<Tally, Out, Ins...>::sum_slab(
	std::index_sequence<Indices...> /*indices*/,
	std::size_t slab,
	sum_type *sums,
	std::uint64_t *counts,
	const Ins *...spectra
) const noexcept
{
	const Tally tally{};
	const auto extent = m_frequencies.get_extent();
	const auto shell_count = m_frequencies.get_shell_count();
	const auto last_axis = m_spectrum_cores[0].get_rank() - 1;
	const std::array<std::ptrdiff_t, sizeof...(Ins)> column_strides = {{
		m_spectrum_cores[Indices].get_stride(last_axis)...
	}};

	const auto first_row = static_cast<std::size_t>(m_slabs.get_first_row(slab));
	const auto last_row = static_cast<std::size_t>(m_slabs.get_end_row(slab));
	for (auto row = first_row; row < last_row; ++row)
	{
		// The row is the row-major position of its leading indices.
		std::uint64_t leading_squared_radius = 0;
		std::array<std::ptrdiff_t, sizeof...(Ins)> offsets{};
		auto remaining = row;
		for (auto axis = last_axis; axis-- > 0;)
		{
			const auto index = remaining % extent;
			remaining /= extent;
			leading_squared_radius += m_frequencies.square_frequency(index);
			for (std::size_t input = 0; input < sizeof...(Ins); ++input)
			{
				offsets[input] += static_cast<std::ptrdiff_t>(index) *
					m_spectrum_cores[input].get_stride(axis);
			}
		}

		half_spectrum_shell_run run(leading_squared_radius, 0);
		for (std::size_t column = 0; column < shell_count; ++column)
		{
			const auto shell = run.get_shell();
			if (shell >= shell_count)
			{
				break;
			}

			const auto multiplicity = m_frequencies.get_multiplicity(column);
			sums[shell] = tally(
				sums[shell],
				static_cast<double>(multiplicity),
				load(
					spectra + offsets[Indices] +
						static_cast<std::ptrdiff_t>(column) *
							column_strides[Indices]
				)...
			);
			counts[shell] += multiplicity;
			run.advance();
		}
	}
}

} // namespace cpu
} // namespace rexlib
