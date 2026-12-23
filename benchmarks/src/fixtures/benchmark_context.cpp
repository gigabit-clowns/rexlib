// SPDX-License-Identifier: GPL-3.0-only

#include "benchmark_context.hpp"

#include <fixtures/conformance_environment.hpp>

#include <rexlib/core/dispatch/dispatcher.hpp>
#include <rexlib/core/hardware/device_context.hpp>

namespace rexlib
{

execution_context make_benchmark_context()
{
	const auto &environment = conformance_environment::get_current();
	return execution_context(
		device_context(environment.get_session()),
		make_eager_dispatcher(environment.get_program_service())
	);
}

} // namespace rexlib
