// SPDX-License-Identifier: GPL-3.0-only

#include "scan_kernel.hpp"

#include <backends/cpu/numerical/load_store.hpp>

namespace rexlib
{
namespace cpu
{

template <typename Fold>
template <typename Out, typename In>
inline
void scan_kernel<Fold>::seed(Out *result, const In *value) const noexcept
{
	using accumulator_type = typename element_compute_type<Out>::type;

	store(result, static_cast<accumulator_type>(load(value)));
}

template <typename Fold>
template <typename Out, typename In>
inline
void scan_kernel<Fold>::step(
	Out *result,
	const Out *previous,
	const In *value
) const noexcept
{
	using accumulator_type = typename element_compute_type<Out>::type;

	const auto next = m_fold(
		load(previous),
		static_cast<accumulator_type>(load(value))
	);
	store(result, next);
}

template <typename Fold>
template <typename Out, typename In>
inline
void scan_kernel<Fold>::scan_line(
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
