// SPDX-License-Identifier: GPL-3.0-only

#include "array_implementation.hpp"

namespace rexlib
{

inline
array_implementation::memory_record::memory_record(bool known_contents)
	: m_contents(known_contents)
{
}

inline
access_hazard_tracker&
array_implementation::memory_record::get_tracker() noexcept
{
	return m_tracker;
}

inline
content_stamp_source&
array_implementation::memory_record::get_contents() noexcept
{
	return m_contents;
}

inline
array_implementation::array_implementation(
	std::shared_ptr<buffer> storage,
	array_descriptor descriptor
)
	: array_implementation(std::move(storage), std::move(descriptor), false)
{
}

inline
array_implementation::array_implementation(
	const array_implementation &source,
	array_descriptor descriptor
)
	: m_storage(source.m_storage)
	, m_record(source.m_record)
	, m_descriptor(std::move(descriptor))
{
}

inline
array_implementation::array_implementation(
	std::shared_ptr<buffer> storage,
	array_descriptor descriptor,
	bool known_contents
)
	: m_storage(std::move(storage))
	, m_record(std::make_shared<memory_record>(known_contents))
	, m_descriptor(std::move(descriptor))
{
}

inline
array_implementation array_implementation::make_allocated(
	std::shared_ptr<buffer> storage,
	array_descriptor descriptor
)
{
	return array_implementation(
		std::move(storage),
		std::move(descriptor),
		true
	);
}

inline
const array_descriptor& array_implementation::get_descriptor() const noexcept
{
	return m_descriptor;
}

inline
buffer* array_implementation::get_storage() const noexcept
{
	return m_storage.get();
}

inline
const std::shared_ptr<buffer>&
array_implementation::share_storage() const noexcept
{
	return m_storage;
}

inline
access_hazard_tracker*
array_implementation::get_access_hazard_tracker() const noexcept
{
	return m_record ? &m_record->get_tracker() : nullptr;
}

inline
content_stamp_source*
array_implementation::get_content_stamp_source() const noexcept
{
	return m_record ? &m_record->get_contents() : nullptr;
}

} // namespace rexlib
