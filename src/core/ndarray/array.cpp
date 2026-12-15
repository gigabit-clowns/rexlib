// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/ndarray/array.hpp>

#include "array_implementation.hpp"

namespace rexlib
{

array::array() = default;
array::array(array&& other) noexcept = default;
array::~array() = default;
array& array::operator=(array&& other) noexcept = default;

array::array(
	std::shared_ptr<buffer> storage,
	array_descriptor descriptor
)
	: array(
		std::make_shared<array_implementation>(
			std::move(storage),
			std::move(descriptor)
		)
	)
{
}

array::array(
	std::shared_ptr<const array_implementation> implementation
) noexcept
	: m_implementation(std::move(implementation))
{
}

const array_descriptor& array::get_descriptor() const noexcept
{
	static const array_descriptor empty_descriptor;
	return
		m_implementation ?
		m_implementation->get_descriptor() :
		empty_descriptor;
}

buffer* array::get_storage() noexcept
{
	return
		m_implementation ?
		m_implementation->get_storage() :
		nullptr;
}

const buffer* array::get_storage() const noexcept
{
	return
		m_implementation ?
		m_implementation->get_storage() :
		nullptr;
}

std::shared_ptr<buffer> array::share_storage() noexcept
{
	if (!m_implementation)
	{
		return nullptr;
	}

	// Whoever holds the buffer can write it at any time from now on.
	m_implementation->get_content_stamp_source()->revoke();
	return m_implementation->share_storage();
}

std::shared_ptr<const buffer> array::share_storage() const noexcept
{
	return
		m_implementation ?
		m_implementation->share_storage() :
		nullptr;
}

array array::share() noexcept
{
	return array(m_implementation);
}

const_array array::share() const noexcept
{
	return const_array(m_implementation);
}

const_array array::share_const() const noexcept
{
	return const_array(m_implementation);
}

access_hazard_tracker*
array::get_access_hazard_tracker() const noexcept
{
	return
		m_implementation ?
		m_implementation->get_access_hazard_tracker() :
		nullptr;
}

const array_implementation* array::get_implementation() const noexcept
{
	return m_implementation.get();
}

} // namespace rexlib
