// SPDX-License-Identifier: GPL-3.0-only

#include "reduction_accumulators.hpp"

#include <backends/cpu/loops/indices/element_index.hpp>
#include <backends/cpu/loops/strides/operand_pointers.hpp>

#include <rexlib/core/platform/assert.hpp>

#include <algorithm>
#include <initializer_list>
#include <limits>

namespace rexlib
{
namespace cpu
{
namespace detail
{

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::reduction_accumulators(
	const Kernel &kernel,
	const kept_strides &kept_inner_strides,
	const reduced_strides &reduced_inner_strides,
	const output_stride_array &output_strides,
	std::size_t reduction_count
)
	: m_kernel(kernel)
	, m_kept_strides(kept_inner_strides)
	, m_reduced_strides(reduced_inner_strides)
	, m_output_strides(output_strides)
	, m_reduction_count(reduction_count)
{
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
template <typename IndexRun>
inline
void reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::seed(
	const input_pointers &inputs,
	std::size_t width,
	const IndexRun &index_run
)
{
	seed(
		inputs,
		width,
		index_run,
		accumulator_indices(),
		input_indices()
	);
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
template <typename IndexRun>
inline
void reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::combine(
	const input_pointers &inputs,
	std::size_t width,
	std::size_t count,
	const IndexRun &index_run
)
{
	combine(
		inputs,
		width,
		count,
		index_run,
		strip_outermost(),
		accumulator_indices()
	);
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
std::size_t reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::preferred_run_length(std::size_t width) noexcept
{
	return preferred_run_length(width, strip_outermost());
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
void reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::set_identity(std::size_t width)
{
	set_identity(width, identity_available());
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
void reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::finalize(const output_pointers &outputs, std::size_t width)
{
	finalize(outputs, width, accumulator_indices(), output_indices());
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
void reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::save(
	partial_buffers &buffers,
	std::size_t slot,
	std::size_t width
) const
{
	save(buffers, slot, width, accumulator_indices());
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
void reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::merge_all(
	const partial_buffers &buffers,
	std::size_t slot,
	std::size_t stride,
	std::size_t chunk_count,
	std::size_t width
)
{
	merge_all(
		buffers,
		slot,
		stride,
		chunk_count,
		width,
		accumulator_indices()
	);
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
std::size_t reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::preferred_run_length(
	std::size_t,
	std::true_type
) noexcept
{
	return std::numeric_limits<std::size_t>::max();
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
std::size_t reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::preferred_run_length(
	std::size_t width,
	std::false_type
) noexcept
{
	REXLIB_CONST_CONSTEXPR std::size_t element_footprint =
		accumulator_footprint<type_list<Ins...>>::value;

	const auto span = std::max<std::size_t>(width*element_footprint, 1);
	return std::max<std::size_t>(
		detail::reduction_strip_pass_budget / span,
		1
	);
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
template <typename IndexRun, std::size_t... As, std::size_t... Is>
inline
void reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::seed(
	const input_pointers &inputs,
	std::size_t width,
	const IndexRun &index_run,
	std::index_sequence<As...>,
	std::index_sequence<Is...>
)
{
	const auto index = get_kernel_index(index_run);
	for (std::size_t j = 0; j < width; ++j)
	{
		const auto element = step_pointers(
			inputs,
			j,
			m_kept_strides,
			input_indices()
		);

		invoke_with_index(
			[this] (auto &&...arguments)
			{
				m_kernel.seed(
					std::forward<decltype(arguments)>(arguments)...
				);
			},
			index,
			std::get<As>(m_tiles)[j]...,
			std::get<Is>(element)...
		);
	}
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
template <typename IndexRun, std::size_t... As>
inline
void reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::combine(
	const input_pointers &inputs,
	std::size_t width,
	std::size_t count,
	const IndexRun &index_run,
	std::true_type,
	std::index_sequence<As...>
)
{
	for (std::size_t j = 0; j < width; ++j)
	{
		const auto column = step_pointers(
			inputs,
			j,
			m_kept_strides,
			input_indices()
		);

		invoke_with_index(
			[this] (auto &&...arguments)
			{
				m_kernel.combine_run(
					std::forward<decltype(arguments)>(arguments)...
				);
			},
			index_run,
			std::make_tuple(&std::get<As>(m_tiles)[j]...),
			column,
			m_reduced_strides,
			count
		);
	}
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
template <typename IndexRun, std::size_t... As>
inline
void reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::combine(
	const input_pointers &inputs,
	std::size_t width,
	std::size_t count,
	const IndexRun &index_run,
	std::false_type,
	std::index_sequence<As...>
)
{
	invoke_with_index(
		[this] (auto &&...arguments)
		{
			m_kernel.combine_strip(
				std::forward<decltype(arguments)>(arguments)...
			);
		},
		index_run,
		std::make_tuple(std::get<As>(m_tiles).data()...),
		inputs,
		m_kept_strides,
		m_reduced_strides,
		width,
		count
	);
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
void reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::set_identity(std::size_t width, std::true_type)
{
	set_identity(width, accumulator_indices());
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
void reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::set_identity(std::size_t, std::false_type) const
{
	// The rule of an operation without an identity admits no empty
	// reduction. Every kernel without one instantiates this, so the check
	// can only be made when it runs.
	// NOLINTNEXTLINE(misc-static-assert)
	REXLIB_ASSERT(false);
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
template <std::size_t... As>
inline
void reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::set_identity(std::size_t width, std::index_sequence<As...>)
{
	for (std::size_t j = 0; j < width; ++j)
	{
		m_kernel.identity(std::get<As>(m_tiles)[j]...);
	}
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
template <std::size_t... As, std::size_t... Os>
inline
void reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::finalize(
	const output_pointers &outputs,
	std::size_t width,
	std::index_sequence<As...>,
	std::index_sequence<Os...>
)
{
	for (std::size_t j = 0; j < width; ++j)
	{
		const auto element = step_pointers(
			outputs,
			j,
			m_output_strides,
			output_indices()
		);

		m_kernel.finalize(
			std::get<Os>(element)...,
			std::get<As>(m_tiles)[j]...,
			m_reduction_count
		);
	}
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
template <std::size_t... As>
inline
void reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::save(
	partial_buffers &buffers,
	std::size_t slot,
	std::size_t width,
	std::index_sequence<As...>
) const
{
	for (std::size_t j = 0; j < width; ++j)
	{
		(void) std::initializer_list<int> {
			(
				std::get<As>(buffers)[slot + j] =
					std::get<As>(m_tiles)[j],
				0
			)...
		};
	}
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
template <std::size_t... As>
inline
void reduction_accumulators<
	Kernel,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::merge_all(
	const partial_buffers &buffers,
	std::size_t slot,
	std::size_t stride,
	std::size_t chunk_count,
	std::size_t width,
	std::index_sequence<As...>
)
{
	for (std::size_t j = 0; j < width; ++j)
	{
		// The first chunk is the answer so far, for the reason a fold is
		// seeded from an element rather than from an identity.
		(void) std::initializer_list<int> {
			(
				std::get<As>(m_tiles)[j] =
					std::get<As>(buffers)[slot + j],
				0
			)...
		};

		for (std::size_t c = 1; c < chunk_count; ++c)
		{
			const auto other = c*stride + slot + j;
			m_kernel.merge(
				std::get<As>(m_tiles)[j]...,
				std::get<As>(buffers)[other]...
			);
		}
	}
}

} // namespace detail
} // namespace cpu
} // namespace rexlib
