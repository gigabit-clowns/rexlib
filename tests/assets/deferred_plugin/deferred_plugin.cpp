// SPDX-License-Identifier: GPL-3.0-only

#include "deferred_device_backend.hpp"

#include <rexlib/core/hardware/device_service.hpp>
#include <rexlib/core/plugin.hpp>
#include <rexlib/core/plugin_definition.hpp>
#include <rexlib/core/service_catalog.hpp>

#include <memory>
#include <string>

namespace rexlib
{

class deferred_plugin final
	: public plugin
{
public:
	const std::string& get_name() const noexcept override
	{
		static const std::string name("deferred-plugin");
		return name;
	}

	version get_version() const noexcept override
	{
		return version(1, 0, 0);
	}

	void register_at(service_catalog &catalog) const override
	{
		catalog.get_service<device_service>()->register_backend(
			std::make_unique<deferred_device_backend>()
		);
	}
};

} // namespace rexlib

REXLIB_DEFINE_PLUGIN(rexlib::deferred_plugin);
