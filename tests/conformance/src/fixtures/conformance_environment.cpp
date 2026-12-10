// SPDX-License-Identifier: GPL-3.0-only

#include "conformance_environment.hpp"

#include <rexlib/core/hardware/device_service.hpp>

#include <stdexcept>

namespace rexlib
{

conformance_environment::conformance_environment(
	const device_index &device,
	unsupported_policy policy
)
	: m_device(device)
	, m_unsupported_policy(policy)
{
	discover_plugins(m_plugins);
	register_all_plugins_at(m_plugins, m_catalog);

	m_session = m_catalog.get_service<device_service>()
		->create_device_session(m_device);
	m_program_service = m_catalog.get_service<program_service>();
}

const device_index& conformance_environment::get_device() const noexcept
{
	return m_device;
}

const std::shared_ptr<device_session>&
conformance_environment::get_session() const noexcept
{
	return m_session;
}

const std::shared_ptr<program_service>&
conformance_environment::get_program_service() const noexcept
{
	return m_program_service;
}

unsupported_policy
conformance_environment::get_unsupported_policy() const noexcept
{
	return m_unsupported_policy;
}

const conformance_environment& conformance_environment::get_current()
{
	const auto *environment = get_current_slot();
	if (!environment)
	{
		throw std::logic_error(
			"conformance_environment: No environment is current."
		);
	}

	return *environment;
}

void conformance_environment::set_current(
	const conformance_environment *environment
) noexcept
{
	get_current_slot() = environment;
}

const conformance_environment*&
conformance_environment::get_current_slot() noexcept
{
	static const conformance_environment *current = nullptr;
	return current;
}

} // namespace rexlib
