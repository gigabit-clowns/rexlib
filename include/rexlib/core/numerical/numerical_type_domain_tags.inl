// SPDX-License-Identifier: GPL-3.0-only

#include "numerical_type_domain_tags.hpp"

// Before C++17 a constexpr static data member that is bound to a reference
// needs a definition outside its class. From C++17 it is inline.
#if !REXLIB_HAS_CPP17

namespace rexlib
{

namespace detail
{

template <typename Domain>
REXLIB_CONST_CONSTEXPR numerical_type_domain
domain_union_value<Domain>::value;

template <typename Domain, typename... Rest>
REXLIB_CONST_CONSTEXPR numerical_type_domain
domain_union_value<Domain, Rest...>::value;

template <typename Domain>
REXLIB_CONST_CONSTEXPR numerical_type_domain
domain_intersection_value<Domain>::value;

template <typename Domain, typename... Rest>
REXLIB_CONST_CONSTEXPR numerical_type_domain
domain_intersection_value<Domain, Rest...>::value;

template <typename Derived>
REXLIB_CONST_CONSTEXPR numerical_type_domain
any_type_domain_value<Derived>::value;

} // namespace detail

template <numerical_type_category Category>
REXLIB_CONST_CONSTEXPR numerical_type_domain
category_type_domain<Category>::value;

template <numerical_type Type>
REXLIB_CONST_CONSTEXPR numerical_type_domain single_type_domain<Type>::value;

template <typename... Domains>
REXLIB_CONST_CONSTEXPR numerical_type_domain domain_union<Domains...>::value;

template <typename... Domains>
REXLIB_CONST_CONSTEXPR numerical_type_domain
domain_intersection<Domains...>::value;

template <typename Domain, typename Excluded>
REXLIB_CONST_CONSTEXPR numerical_type_domain
domain_difference<Domain, Excluded>::value;

} // namespace rexlib

#endif
