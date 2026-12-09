// SPDX-License-Identifier: GPL-3.0-only

#include "cuda_plugin.hpp"

#include "dispatch/cuda_program_builder_registry.hpp"
#include "hardware/cuda_device_backend.hpp"

#include <rexlib/core/dispatch/program_service.hpp>
#include <rexlib/core/hardware/device_service.hpp>
#include <rexlib/core/service_catalog.hpp>

namespace rexlib
{
namespace cuda
{

const std::string cuda_plugin::name = "rexlib-cuda";

const std::string& cuda_plugin::get_name() const noexcept
{
	return name;
}

version cuda_plugin::get_version() const noexcept
{
	return version(
		REXLIB_CUDA_VERSION_MAJOR,
		REXLIB_CUDA_VERSION_MINOR,
		REXLIB_CUDA_VERSION_PATCH
	);
}

void cuda_plugin::register_at(service_catalog& catalog) const
{
	const auto device_service =
		catalog.get_service<rexlib::device_service>();
	cuda_device_backend::register_at(*device_service);
	get_cuda_program_builder_registry().register_all(
		*catalog.get_service<program_service>()
	);
}

} // namespace cuda
} // namespace rexlib
