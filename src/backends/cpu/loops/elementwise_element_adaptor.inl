// SPDX-License-Identifier: GPL-3.0-only

#include "elementwise_element_adaptor.hpp"

#include <backends/cpu/loops/indices/element_index.hpp>

namespace rexlib
{
namespace cpu
{

template <typename Kernel>
inline
elementwise_element_adaptor<Kernel>::elementwise_element_adaptor(
	Kernel kernel
)
	: m_kernel(std::move(kernel))
{
}

template <typename Kernel>
template <typename... Pointers, typename... Strides>
inline
void elementwise_element_adaptor<Kernel>::operator()(
	const std::tuple<Pointers...> &pointers,
	const std::tuple<Strides...> &strides,
	std::size_t count
) const
{
	run(
		pointers,
		strides,
		count,
		no_index_tag(),
		std::index_sequence_for<Pointers...>()
	);
}

template <typename Kernel>
template <typename... Pointers, typename... Strides, typename IndexRun>
inline
void elementwise_element_adaptor<Kernel>::operator()(
	const std::tuple<Pointers...> &pointers,
	const std::tuple<Strides...> &strides,
	std::size_t count,
	const IndexRun &index_run
) const
{
	run(
		pointers,
		strides,
		count,
		index_run,
		std::index_sequence_for<Pointers...>()
	);
}

template <typename Kernel>
template <
	typename... Pointers,
	typename... Strides,
	typename IndexRun,
	std::size_t... Is
>
inline
void elementwise_element_adaptor<Kernel>::run(
	const std::tuple<Pointers...> &pointers,
	const std::tuple<Strides...> &strides,
	std::size_t count,
	const IndexRun &index_run,
	std::index_sequence<Is...>
) const
{
	static_assert(
		sizeof...(Pointers) == sizeof...(Strides),
		"Pointer count and stride count must match."
	);

	// A stride tag converts to a constant, so an operand that is contiguous
	// or broadcast along the run is stepped by a constant known here.
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto step = static_cast<std::ptrdiff_t>(i);
		invoke_with_index(
			m_kernel,
			get_kernel_index(
				advance_index_run(index_run, i)
			),
			(
				std::get<Is>(pointers) +
				step * static_cast<std::ptrdiff_t>(std::get<Is>(strides))
			)...
		);
	}
}

template <typename Kernel>
inline
elementwise_element_adaptor<Kernel>
make_elementwise_element_adaptor(Kernel kernel)
{
	return elementwise_element_adaptor<Kernel>(std::move(kernel));
}

} // namespace cpu
} // namespace rexlib
