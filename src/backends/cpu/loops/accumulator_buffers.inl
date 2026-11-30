// SPDX-License-Identifier: GPL-3.0-only

#include "accumulator_buffers.hpp"

#include <initializer_list>

namespace rexlib
{
namespace cpu
{
namespace detail
{

// NOLINTBEGIN(cppcoreguidelines-avoid-c-arrays)
template <typename... Accumulators, std::size_t... As>
inline
void allocate_accumulator_buffers(
	std::tuple<std::unique_ptr<Accumulators[]>...> &buffers,
	std::size_t size,
	std::index_sequence<As...>
)
{
	// make_unique for an array type value-initializes, so this keeps the
	// zeroing the explicit new Accumulators[size]() did.
	(void) std::initializer_list<int> {
		(
			std::get<As>(buffers) = std::make_unique<Accumulators[]>(size),
			0
		)...
	};
}

template <typename... Accumulators>
inline
void allocate_accumulator_buffers(
	std::tuple<std::unique_ptr<Accumulators[]>...> &buffers,
	std::size_t size
)
{
	allocate_accumulator_buffers(
		buffers,
		size,
		std::index_sequence_for<Accumulators...>()
	);
}
// NOLINTEND(cppcoreguidelines-avoid-c-arrays)

} // namespace detail
} // namespace cpu
} // namespace rexlib
