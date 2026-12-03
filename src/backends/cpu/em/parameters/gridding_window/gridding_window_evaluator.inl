// SPDX-License-Identifier: GPL-3.0-only

#include "gridding_window_evaluator.hpp"

#include <rexlib/em/ops/parameters/gridding_profile.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
gridding_window_evaluator<T>::gridding_window_evaluator(
	const em::gridding_window &window
)
	: m_evaluator(make_evaluator(window))
{
}

template <typename T>
template <typename Visitor>
inline
auto gridding_window_evaluator<T>::visit(Visitor &&visitor) const
	-> decltype(std::forward<Visitor>(visitor)(box_window()))
{
	return boost::variant2::visit(
		std::forward<Visitor>(visitor),
		m_evaluator
	);
}

template <typename T>
inline
typename gridding_window_evaluator<T>::evaluator_type
gridding_window_evaluator<T>::make_evaluator(
	const em::gridding_window &window
)
{
	switch (window.get_profile())
	{
	case em::gridding_profile::box:
		return box_window();
	case em::gridding_profile::triangle:
		return triangle_window();
	case em::gridding_profile::kaiser_bessel:
		break;
	}

	return kaiser_bessel_window<T>(
		window.get_half_width(),
		window.get_shape()
	);
}

} // namespace cpu
} // namespace rexlib
