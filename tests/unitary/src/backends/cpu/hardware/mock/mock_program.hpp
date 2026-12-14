// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>

#include <trompeloeil.hpp>

namespace rexlib
{
namespace cpu
{

class mock_program final
	: public cpu_program
{
public:
	MAKE_CONST_MOCK5(
		execute,
		void(
			span<const std::shared_ptr<buffer>> outputs,
			span<const std::shared_ptr<const buffer>> inputs,
			span<const content_stamp> input_stamps,
			span<const std::shared_ptr<buffer>> scratch,
			thread_pool &pool
		),
		override
	);
};

} // namespace cpu
} // namespace rexlib
