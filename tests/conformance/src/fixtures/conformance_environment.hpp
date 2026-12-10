// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "conformance_dispatcher.hpp"

#include <rexlib/core/plugin_manager.hpp>
#include <rexlib/core/service_catalog.hpp>
#include <rexlib/core/dispatch/program_service.hpp>
#include <rexlib/core/hardware/device_index.hpp>
#include <rexlib/core/hardware/device_session.hpp>

#include <memory>

namespace rexlib
{

/**
 * @brief The device the conformance suite runs on, what it is reached
 * through, and what a case does when it cannot run there.
 *
 * Holds a catalog with the built-in backends and every plugin of the search
 * path, and one session of the device named on the command line. The test
 * runner makes one before any case runs and keeps it until the last case
 * ends; the cases reach it through get_current().
 */
class conformance_environment
{
public:
	/**
	 * @brief Open a session of a device.
	 *
	 * @param device The device, whose backend is built in or is provided by a
	 * plugin of the search path.
	 * @param policy What a case does with an operation the device cannot
	 * run.
	 * @throws std::invalid_argument When no backend of that name is
	 * registered, or the backend has no such device.
	 */
	conformance_environment(
		const device_index &device,
		unsupported_policy policy
	);

	conformance_environment(const conformance_environment &other) = delete;
	conformance_environment(conformance_environment &&other) = delete;
	~conformance_environment() = default;

	conformance_environment&
	operator=(const conformance_environment &other) = delete;
	conformance_environment&
	operator=(conformance_environment &&other) = delete;

	const device_index& get_device() const noexcept;
	const std::shared_ptr<device_session>& get_session() const noexcept;
	const std::shared_ptr<program_service>&
	get_program_service() const noexcept;
	unsupported_policy get_unsupported_policy() const noexcept;

	/**
	 * @brief Get the environment the cases run in.
	 *
	 * @throws std::logic_error When no environment is current.
	 */
	static const conformance_environment& get_current();

	/**
	 * @brief Make an environment the one the cases run in, or none.
	 *
	 * @param environment The environment, which must outlive the cases, or
	 * nullptr.
	 */
	static void set_current(
		const conformance_environment *environment
	) noexcept;

private:
	plugin_manager m_plugins;
	service_catalog m_catalog;
	device_index m_device;
	std::shared_ptr<device_session> m_session;
	std::shared_ptr<program_service> m_program_service;
	unsupported_policy m_unsupported_policy;

	static const conformance_environment*& get_current_slot() noexcept;
};

} // namespace rexlib
