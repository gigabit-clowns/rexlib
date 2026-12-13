// SPDX-License-Identifier: GPL-3.0-only

#include "cpu_device_properties.hpp"

#include <rexlib/core/hardware/device_type.hpp>
#include <rexlib/core/system/host.hpp>

namespace rexlib
{
namespace cpu
{

device_properties make_cpu_device_properties()
{
	device_properties result;
	result.set_name(get_hostname());
	result.set_type(device_type::cpu);
	result.set_physical_location("");
	result.set_total_memory_bytes(get_total_system_memory());
	result.set_optimal_data_alignment(64); //AVX-512
	return result;
}

} // namespace cpu
} // namespace rexlib
