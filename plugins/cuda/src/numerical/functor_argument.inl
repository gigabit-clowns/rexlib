// SPDX-License-Identifier: GPL-3.0-only

#include "functor_argument.hpp"

namespace rexlib
{
namespace cuda
{

template <typename T>
inline
T compute_value_cast(const scalar_value &value, std::false_type /*is_complex*/)
{
	return scalar_value_cast<T>(value);
}

template <typename T>
inline
T compute_value_cast(const scalar_value &value, std::true_type /*is_complex*/)
{
	const auto host =
		scalar_value_cast<std::complex<typename T::value_type>>(value);

	return T(host.real(), host.imag());
}

template <typename T>
inline
T compute_value_cast(const scalar_value &value)
{
	return compute_value_cast<T>(value, is_device_complex<T>());
}

template <typename T, typename Argument>
inline
const Argument& make_functor_argument(
	const Argument &argument,
	std::false_type /*is_scalar*/
) noexcept
{
	return argument;
}

template <typename T, typename Argument>
inline
T make_functor_argument(
	const Argument &argument,
	std::true_type /*is_scalar*/
)
{
	return compute_value_cast<T>(argument);
}

template <typename T, typename Argument>
inline
decltype(auto) make_functor_argument(const Argument &argument)
{
	return make_functor_argument<T>(
		argument,
		std::is_same<Argument, scalar_value>()
	);
}

} // namespace cuda
} // namespace rexlib
