// SPDX-License-Identifier: GPL-3.0-only

#include "reduction_element_adaptor.hpp"

#include <backends/cpu/loops/indices/element_index.hpp>
#include <backends/cpu/loops/strides/operand_pointers.hpp>

#include <rexlib/core/platform/constexpr.hpp>

#include <initializer_list>
#include <tuple>

namespace rexlib
{
namespace cpu
{

template <typename Kernel>
inline
reduction_element_adaptor<Kernel>::reduction_element_adaptor(
	Kernel kernel
)
	: m_kernel(std::move(kernel))
{
}

template <typename Kernel>
template <typename... Args>
inline
void reduction_element_adaptor<Kernel>::seed(Args &&...args) const
{
	m_kernel.seed(std::forward<Args>(args)...);
}

template <typename Kernel>
template <typename... Args>
inline
void reduction_element_adaptor<Kernel>::merge(Args &&...args) const
{
	m_kernel.merge(std::forward<Args>(args)...);
}

template <typename Kernel>
template <typename... Args>
inline
void reduction_element_adaptor<Kernel>::finalize(Args &&...args) const
{
	m_kernel.finalize(std::forward<Args>(args)...);
}

template <typename Kernel>
template <typename... Accumulators, typename K>
inline
auto reduction_element_adaptor<Kernel>::identity(
	Accumulators &...accumulators
) const
	-> decltype(std::declval<const K&>().identity(accumulators...))
{
	return m_kernel.identity(accumulators...);
}

template <typename Kernel>
template <typename... Accumulators, typename... Ins, typename... Strides>
inline
void reduction_element_adaptor<Kernel>::combine_run(
	const std::tuple<Accumulators*...> &accumulators,
	const std::tuple<const Ins*...> &inputs,
	const std::tuple<Strides...> &strides,
	std::size_t count
) const
{
	combine_run(accumulators, inputs, strides, count, no_index_tag());
}

template <typename Kernel>
template <
	typename... Accumulators,
	typename... Ins,
	typename... Strides,
	typename IndexRun
>
inline
void reduction_element_adaptor<Kernel>::combine_run(
	const std::tuple<Accumulators*...> &accumulators,
	const std::tuple<const Ins*...> &inputs,
	const std::tuple<Strides...> &strides,
	std::size_t count,
	const IndexRun &index_run
) const
{
	combine_run(
		accumulators,
		inputs,
		strides,
		count,
		index_run,
		lane_folding(),
		std::index_sequence_for<Accumulators...>(),
		std::index_sequence_for<Ins...>()
	);
}

template <typename Kernel>
template <typename Index, typename... Arguments>
inline
void reduction_element_adaptor<Kernel>::seed_element(
	const Index &index,
	Arguments &&...arguments
) const
{
	invoke_with_index(
		[this] (auto &&...forwarded)
		{
			m_kernel.seed(std::forward<decltype(forwarded)>(forwarded)...);
		},
		index,
		std::forward<Arguments>(arguments)...
	);
}

template <typename Kernel>
template <typename Index, typename... Arguments>
inline
void reduction_element_adaptor<Kernel>::combine_element(
	const Index &index,
	Arguments &&...arguments
) const
{
	invoke_with_index(
		[this] (auto &&...forwarded)
		{
			m_kernel.combine(std::forward<decltype(forwarded)>(forwarded)...);
		},
		index,
		std::forward<Arguments>(arguments)...
	);
}

template <typename Kernel>
template <
	typename... Accumulators,
	typename... Ins,
	typename... Strides,
	typename IndexRun,
	std::size_t... As,
	std::size_t... Is
>
inline
void reduction_element_adaptor<Kernel>::combine_run(
	const std::tuple<Accumulators*...> &accumulators,
	const std::tuple<const Ins*...> &inputs,
	const std::tuple<Strides...> &strides,
	std::size_t count,
	const IndexRun &index_run,
	std::false_type,
	std::index_sequence<As...>,
	std::index_sequence<Is...> input_indices
) const
{
	// The run is folded into copies of the accumulators, which no input can
	// alias, and they are written back once.
	auto folded = std::make_tuple(*std::get<As>(accumulators)...);
	for (std::size_t e = 0; e < count; ++e)
	{
		const auto element =
			detail::step_pointers(inputs, e, strides, input_indices);

		combine_element(
			get_kernel_index(advance_index_run(index_run, e)),
			std::get<As>(folded)...,
			std::get<Is>(element)...
		);
	}

	(void) std::initializer_list<int> {
		(*std::get<As>(accumulators) = std::get<As>(folded), 0)...
	};
}

template <typename Kernel>
template <
	typename... Accumulators,
	typename... Ins,
	typename... Strides,
	typename IndexRun,
	std::size_t... As,
	std::size_t... Is
>
inline
void reduction_element_adaptor<Kernel>::combine_run(
	const std::tuple<Accumulators*...> &accumulators,
	const std::tuple<const Ins*...> &inputs,
	const std::tuple<Strides...> &strides,
	std::size_t count,
	const IndexRun &index_run,
	std::true_type,
	std::index_sequence<As...> accumulator_indices,
	std::index_sequence<Is...> input_indices
) const
{
	REXLIB_CONST_CONSTEXPR std::size_t lanes =
		reduction_fold_lane_count<type_list<Accumulators...>>::value;

	// A run with less than one element per lane twice over has nothing to
	// deal: seeding the lanes and merging them back would cost more than the
	// independence is worth. See config.hpp for where that bound comes from.
	if (count < 2*lanes)
	{
		combine_run(
			accumulators,
			inputs,
			strides,
			count,
			index_run,
			std::false_type(),
			accumulator_indices,
			input_indices
		);
		return;
	}

	typename detail::accumulator_tiles<
		type_list<Accumulators...>,
		lanes
	>::type parts;

	// Every lane starts from an element of its own, for the reason the fold
	// as a whole is seeded from one rather than from an identity.
	for (std::size_t lane = 0; lane < lanes; ++lane)
	{
		const auto element =
			detail::step_pointers(inputs, lane, strides, input_indices);

		seed_element(
			get_kernel_index(
				advance_index_run(index_run, lane)
			),
			std::get<As>(parts)[lane]...,
			std::get<Is>(element)...
		);
	}

	// Consecutive elements to consecutive lanes, so that one deal reads one
	// contiguous stretch of each input.
	std::size_t e = lanes;
	for (; e + lanes <= count; e += lanes)
	{
		for (std::size_t lane = 0; lane < lanes; ++lane)
		{
			const auto element = detail::step_pointers(
				inputs,
				e + lane,
				strides,
				input_indices
			);

			combine_element(
				get_kernel_index(
					advance_index_run(index_run, e + lane)
				),
				std::get<As>(parts)[lane]...,
				std::get<Is>(element)...
			);
		}
	}

	// What is left is shorter than a deal, so it goes to the first lane
	// rather than to a partial one.
	for (; e < count; ++e)
	{
		const auto element =
			detail::step_pointers(inputs, e, strides, input_indices);

		combine_element(
			get_kernel_index(advance_index_run(index_run, e)),
			std::get<As>(parts)[0]...,
			std::get<Is>(element)...
		);
	}

	// Ascending in the lane index, which is the order the elements were
	// dealt in, so a merge that keeps the earlier of two equal answers keeps
	// the one it would have kept serially among the lanes it sees. Only a
	// kernel that also tolerates elements being dealt apart in the first
	// place reaches this at all.
	for (std::size_t lane = 0; lane < lanes; ++lane)
	{
		m_kernel.merge(
			*std::get<As>(accumulators)...,
			std::get<As>(parts)[lane]...
		);
	}
}

template <typename Kernel>
template <
	typename... Accumulators,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
void reduction_element_adaptor<Kernel>::combine_strip(
	const std::tuple<Accumulators*...> &accumulators,
	const std::tuple<const Ins*...> &inputs,
	const std::tuple<KeptStrides...> &kept_strides,
	const std::tuple<ReducedStrides...> &reduced_strides,
	std::size_t width,
	std::size_t count
) const
{
	combine_strip(
		accumulators,
		inputs,
		kept_strides,
		reduced_strides,
		width,
		count,
		no_index_tag()
	);
}

template <typename Kernel>
template <
	typename... Accumulators,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides,
	typename IndexRun
>
inline
void reduction_element_adaptor<Kernel>::combine_strip(
	const std::tuple<Accumulators*...> &accumulators,
	const std::tuple<const Ins*...> &inputs,
	const std::tuple<KeptStrides...> &kept_strides,
	const std::tuple<ReducedStrides...> &reduced_strides,
	std::size_t width,
	std::size_t count,
	const IndexRun &index_run
) const
{
	REXLIB_CONST_CONSTEXPR std::size_t block =
		reduction_strip_block_size<type_list<Accumulators...>>::value;

	REXLIB_CONST_CONSTEXPR std::integral_constant<std::size_t, block> tag {};
	REXLIB_CONST_CONSTEXPR std::index_sequence_for<Accumulators...> as {};
	REXLIB_CONST_CONSTEXPR std::index_sequence_for<Ins...> is {};

	// Over a run this short the walk down the reduced axis that a block reads
	// never gets going, and costs more than holding the accumulators saves.
	// See config.hpp for where the bound comes from.
	if (count < detail::minimum_reduction_strip_block_run)
	{
		fold_strip_columns(
			accumulators,
			inputs,
			kept_strides,
			reduced_strides,
			0,
			width,
			count,
			index_run,
			as,
			is
		);
		return;
	}

	std::size_t first = 0;
	for (; first + block <= width; first += block)
	{
		fold_strip_block(
			accumulators,
			inputs,
			kept_strides,
			reduced_strides,
			first,
			count,
			index_run,
			tag,
			as,
			is
		);
	}

	if (first < width)
	{
		fold_strip_columns(
			accumulators,
			inputs,
			kept_strides,
			reduced_strides,
			first,
			width - first,
			count,
			index_run,
			as,
			is
		);
	}
}

template <typename Kernel>
template <
	std::size_t Block,
	typename... Accumulators,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides,
	typename IndexRun,
	std::size_t... As,
	std::size_t... Is
>
inline
void reduction_element_adaptor<Kernel>::fold_strip_block(
	const std::tuple<Accumulators*...> &accumulators,
	const std::tuple<const Ins*...> &inputs,
	const std::tuple<KeptStrides...> &kept_strides,
	const std::tuple<ReducedStrides...> &reduced_strides,
	std::size_t first,
	std::size_t count,
	const IndexRun &index_run,
	std::integral_constant<std::size_t, Block>,
	std::index_sequence<As...>,
	std::index_sequence<Is...> input_indices
) const
{
	typename detail::accumulator_tiles<
		type_list<Accumulators...>,
		Block
	>::type held;

	// Taken out of the tile once, put back once. Everything between is a
	// value, which is the whole reason the block has a size the compiler
	// knows.
	for (std::size_t b = 0; b < Block; ++b)
	{
		(void) std::initializer_list<int> {
			(
				std::get<As>(held)[b] =
					std::get<As>(accumulators)[first + b],
				0
			)...
		};
	}

	for (std::size_t e = 0; e < count; ++e)
	{
		const auto row =
			detail::step_pointers(inputs, e, reduced_strides, input_indices);
		const auto column =
			detail::step_pointers(row, first, kept_strides, input_indices);
		const auto index =
			get_kernel_index(advance_index_run(index_run, e));

		for (std::size_t b = 0; b < Block; ++b)
		{
			const auto element = detail::step_pointers(
				column,
				b,
				kept_strides,
				input_indices
			);

			combine_element(
				index,
				std::get<As>(held)[b]...,
				std::get<Is>(element)...
			);
		}
	}

	for (std::size_t b = 0; b < Block; ++b)
	{
		(void) std::initializer_list<int> {
			(
				std::get<As>(accumulators)[first + b] =
					std::get<As>(held)[b],
				0
			)...
		};
	}
}

template <typename Kernel>
template <
	typename... Accumulators,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides,
	typename IndexRun,
	std::size_t... As,
	std::size_t... Is
>
inline
void reduction_element_adaptor<Kernel>::fold_strip_columns(
	const std::tuple<Accumulators*...> &accumulators,
	const std::tuple<const Ins*...> &inputs,
	const std::tuple<KeptStrides...> &kept_strides,
	const std::tuple<ReducedStrides...> &reduced_strides,
	std::size_t first,
	std::size_t width,
	std::size_t count,
	const IndexRun &index_run,
	std::index_sequence<As...>,
	std::index_sequence<Is...> input_indices
) const
{
	for (std::size_t e = 0; e < count; ++e)
	{
		const auto row =
			detail::step_pointers(inputs, e, reduced_strides, input_indices);
		const auto column =
			detail::step_pointers(row, first, kept_strides, input_indices);
		const auto index =
			get_kernel_index(advance_index_run(index_run, e));

		for (std::size_t j = 0; j < width; ++j)
		{
			const auto element = detail::step_pointers(
				column,
				j,
				kept_strides,
				input_indices
			);

			combine_element(
				index,
				std::get<As>(accumulators)[first + j]...,
				std::get<Is>(element)...
			);
		}
	}
}

template <typename Kernel>
inline
reduction_element_adaptor<Kernel>
make_reduction_element_adaptor(Kernel kernel)
{
	return reduction_element_adaptor<Kernel>(std::move(kernel));
}

} // namespace cpu
} // namespace rexlib
