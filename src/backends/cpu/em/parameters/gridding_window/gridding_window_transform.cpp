// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/em/parameters/gridding_window/gridding_window_transform.hpp> // editorconfig-checker-disable-line

#include <cmath>

#include <boost/math/constants/constants.hpp>
#include <boost/math/special_functions/sinc.hpp>
#include <boost/math/special_functions/sinhc.hpp>

namespace rexlib
{
namespace cpu
{

gridding_window_transform::gridding_window_transform(
	const em::gridding_window &window
) noexcept
	: m_profile(window.get_profile())
	, m_angular_width(
		boost::math::double_constants::two_pi * window.get_half_width()
	)
	, m_squared_shape(window.get_shape() * window.get_shape())
	, m_normalization(1.0 / boost::math::sinhc_pi(window.get_shape()))
{
}

double gridding_window_transform::evaluate(double frequency) const noexcept
{
	using boost::math::double_constants::pi;

	switch (m_profile)
	{
	case em::gridding_profile::box:
		return boost::math::sinc_pi(pi * frequency);
	case em::gridding_profile::triangle:
	{
		const auto sinc = boost::math::sinc_pi(pi * frequency);
		return sinc * sinc;
	}
	case em::gridding_profile::kaiser_bessel:
		break;
	}

	const auto angle = m_angular_width * frequency;
	const auto squared_root = m_squared_shape - angle * angle;
	const auto value = squared_root >= 0.0
		? boost::math::sinhc_pi(std::sqrt(squared_root))
		: boost::math::sinc_pi(std::sqrt(-squared_root));
	return value * m_normalization;
}

} // namespace cpu
} // namespace rexlib
