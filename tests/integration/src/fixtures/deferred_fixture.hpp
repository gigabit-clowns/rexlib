// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "fixtures/conformance_fixture.hpp"

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/core/plugin_manager.hpp>
#include <rexlib/core/service_catalog.hpp>
#include <rexlib/core/dispatch/dispatcher.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/dispatch/program_service.hpp>
#include <rexlib/core/hardware/command.hpp>
#include <rexlib/core/hardware/command_queue.hpp>
#include <rexlib/core/hardware/command_token.hpp>
#include <rexlib/core/hardware/device_context.hpp>
#include <rexlib/core/hardware/device_index.hpp>
#include <rexlib/core/hardware/device_service.hpp>
#include <rexlib/core/hardware/device_session.hpp>
#include <rexlib/core/hardware/memory_allocator.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/access_hazard_tracker.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <rexlib/tests/assets.hpp>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace rexlib
{

/**
 * @brief A program that calls a function and uses no operand.
 */
class callable_program final
	: public cpu::cpu_program
{
public:
	explicit callable_program(std::function<void()> function)
		: m_function(std::move(function))
	{
	}

	void execute(
		span<const std::shared_ptr<buffer>> /*outputs*/,
		span<const std::shared_ptr<const buffer>> /*inputs*/,
		span<const content_stamp> /*input_stamps*/,
		span<const std::shared_ptr<buffer>> /*scratch*/,
		cpu::thread_pool & /*pool*/
	) const override
	{
		m_function();
	}

private:
	std::function<void()> m_function;
};

/**
 * @brief An allocator whose memory a command still uses.
 *
 * It takes the memory from another allocator, and says of all of it that
 * the command of a token uses it.
 */
class busy_memory_allocator final
	: public memory_allocator
{
public:
	busy_memory_allocator(
		std::shared_ptr<memory_allocator> source,
		command_token user
	)
		: m_source(std::move(source))
		, m_user(std::move(user))
	{
	}

	const memory_resource& get_memory_resource() const noexcept override
	{
		return m_source->get_memory_resource();
	}

	std::size_t get_max_alignment() const noexcept override
	{
		return m_source->get_max_alignment();
	}

	std::shared_ptr<buffer> allocate(
		std::size_t size,
		std::size_t alignment,
		command_queue *queue_hint,
		command_token &pending
	) override
	{
		auto result =
			m_source->allocate(size, alignment, queue_hint, pending);
		pending = m_user;
		return result;
	}

private:
	std::shared_ptr<memory_allocator> m_source;
	command_token m_user;
};

/**
 * @brief The deferred device, whose queues run a command when it is first
 * waited for.
 */
class deferred_fixture
{
public:
	deferred_fixture()
	{
		plugins.load_plugin(get_deferred_plugin_path());
		register_all_plugins_at(plugins, catalog);
		context = make_context("deferred");
	}

	execution_context make_context(const std::string &backend)
	{
		return execution_context(
			device_context(
				catalog.get_service<device_service>()
					->create_device_session(device_index(backend, 0))
			),
			make_eager_dispatcher(catalog.get_service<program_service>())
		);
	}

	// A context whose memory of an affinity is still used by a command.
	execution_context make_busy_context(
		memory_resource_affinity affinity,
		const command_token &user
	) const
	{
		const auto &device = context.get_device_context();
		return context.with_device_context(
			device.with_allocator(
				affinity,
				std::make_shared<busy_memory_allocator>(
					device.get_allocator(affinity),
					user
				)
			)
		);
	}

	array make_array(const std::vector<float32_t> &values) const
	{
		const auto count = values.size();
		return make_host_array(
			context,
			array_descriptor(
				strided_layout::make_contiguous_layout(make_span(&count, 1)),
				numerical_type::float32
			),
			values
		);
	}

	std::vector<float32_t> read(const_array_ref array) const
	{
		return download<float32_t>(context, array);
	}

	command_token submit(std::function<void()> function) const
	{
		return context.get_device_context().get_active_queue()->submit(
			command(std::make_shared<callable_program>(std::move(function)))
		);
	}

	// Whether a command that uses the array has not run yet.
	static bool is_pending(const array &array)
	{
		std::vector<command_token> tokens;
		array.get_access_hazard_tracker()->collect(read_write, tokens);
		return std::any_of(
			tokens.cbegin(),
			tokens.cend(),
			[] (const command_token &token) { return !token.is_complete(); }
		);
	}

	plugin_manager plugins;
	service_catalog catalog;
	execution_context context;
};

} // namespace rexlib
