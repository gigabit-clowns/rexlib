// SPDX-License-Identifier: GPL-3.0-only

#include "cpu_device_session.hpp"

#include <rexlib/backends/cpu/hardware/cpu_device_session.hpp>
#include <rexlib/core/hardware/device_session.hpp>

#include <nanobind/stl/shared_ptr.h>

#include <cstddef>
#include <memory>

namespace rexlib
{
namespace cpu
{

namespace nb = nanobind;

void bind_cpu_device_session(nb::module_ &m)
{
	m.def(
		"create_cpu_device_session",
		static_cast<std::shared_ptr<device_session> (*)(std::size_t)>(
			&create_cpu_device_session
		),
		nb::arg("thread_count")
	);
	m.def(
		"create_cpu_device_session",
		static_cast<std::shared_ptr<device_session> (*)()>(
			&create_cpu_device_session
		)
	);
}

} // namespace cpu
} // namespace rexlib
