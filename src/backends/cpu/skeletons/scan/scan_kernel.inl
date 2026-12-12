// SPDX-License-Identifier: GPL-3.0-only

#include "scan_kernel.hpp"

#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/backends/portable/programs/reduction/accumulate.hpp>

#include <type_traits>

namespace rexlib
{
namespace cpu
{

template <typename Reducer>
template <typename Out, typename In>
inline
void scan_kernel<Reducer>::seed(Out *result, const In *value) const noexcept
{
	using accumulator_type = typename element_compute_type<Out>::type;
	static_assert(
		std::is_same<
			typename Reducer::template accumulator_type<
				accumulator_type,
				typename element_compute_type<In>::type
			>,
			accumulator_type
		>::value,
		"scan_kernel: Expected the reducer to accumulate in the compute type "
		"of the result."
	);

	store(result, m_reducer.template lift<accumulator_type>(load(value)));
}

template <typename Reducer>
template <typename Out, typename In>
inline
void scan_kernel<Reducer>::step(
	Out *result,
	const Out *previous,
	const In *value
) const noexcept
{
	using accumulator_type = typename element_compute_type<Out>::type;

	const accumulator_type next = portable::accumulate(
		m_reducer,
		static_cast<accumulator_type>(load(previous)),
		load(value)
	);
	store(result, next);
}

template <typename Reducer>
template <typename Out, typename In>
inline
void scan_kernel<Reducer>::scan_line(
	Out *result,
	std::ptrdiff_t result_stride,
	const In *value,
	std::ptrdiff_t value_stride,
	std::size_t count
) const noexcept
{
	if (count == 0)
	{
		return;
	}

	Out stored{};
	seed(&stored, value);
	*result = stored;
	for (std::size_t i = 1; i < count; ++i)
	{
		result += result_stride;
		value += value_stride;
		step(&stored, &stored, value);
		*result = stored;
	}
}

} // namespace cpu
} // namespace rexlib
