// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/command_queue.hpp>
#include <rexlib/core/hardware/device_context.hpp>
#include <rexlib/core/hardware/device_properties.hpp>
#include <rexlib/core/hardware/device_session.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <core/ndarray/array_implementation.hpp>

#include "../../hardware/mock/mock_device.hpp"
#include "../../hardware/mock/mock_memory_allocator.hpp"
#include "../../hardware/mock/mock_memory_resource.hpp"

#include <trompeloeil.hpp>

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace rexlib
{
namespace test
{

/**
 * @brief Device context over a mock device, for launching programs.
 *
 * The queue is whatever the test gives: a mock to look at the commands, or
 * the queue of a backend to run them.
 */
class launch_fixture
{
public:
	explicit launch_fixture(std::shared_ptr<command_queue> queue)
		: device(std::make_shared<mock_device>())
		, host_allocator(std::make_shared<mock_memory_allocator>())
		, device_allocator(std::make_shared<mock_memory_allocator>())
		, active_queue(std::move(queue))
	{
		REQUIRE_CALL(
			*device,
			get_memory_resource(memory_resource_affinity::host)
		)
			.LR_RETURN(host_resource);
		REQUIRE_CALL(
			*device,
			get_memory_resource(memory_resource_affinity::device)
		)
			.LR_RETURN(device_resource);
		REQUIRE_CALL(host_resource, create_allocator())
			.RETURN(host_allocator);
		REQUIRE_CALL(device_resource, create_allocator())
			.RETURN(device_allocator);
		REQUIRE_CALL(*device, create_command_queue())
			.RETURN(active_queue);

		context = device_context(
			std::make_shared<device_session>(device, device_properties())
		);
	}

protected:
	static array_descriptor make_descriptor(
		std::vector<std::size_t> extents,
		numerical_type data_type = numerical_type::float32
	)
	{
		return array_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			data_type
		);
	}

	/// An array over storage the library allocated: its contents are known.
	static array make_allocated_array(
		std::shared_ptr<buffer> storage,
		const array_descriptor &descriptor
	)
	{
		return array(
			std::make_shared<const array_implementation>(
				array_implementation::make_allocated(
					std::move(storage),
					descriptor
				)
			)
		);
	}

	std::shared_ptr<mock_device> device;
	std::shared_ptr<mock_memory_allocator> host_allocator;
	std::shared_ptr<mock_memory_allocator> device_allocator;
	mock_memory_resource host_resource;
	mock_memory_resource device_resource;
	std::shared_ptr<command_queue> active_queue;
	device_context context;
};

} // namespace test
} // namespace rexlib
