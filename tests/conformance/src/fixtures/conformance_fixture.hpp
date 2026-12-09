// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "conformance_dispatcher.hpp"
#include "conformance_environment.hpp"

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/transfer.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/device_context.hpp>
#include <rexlib/core/hardware/memory_resource.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/hardware/memory_resource_kind.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <memory>
#include <vector>

namespace rexlib
{

/**
 * @brief The base of every case of the conformance suite.
 *
 * Runs on the device of the current conformance_environment. A case writes
 * its inputs on the host and moves them to the device with upload, runs the
 * operation through context, and reads its outputs back with download.
 */
class conformance_fixture
{
public:
	conformance_fixture()
		: context(make_context(conformance_environment::get_current()))
	{
	}

protected:
	array_descriptor make_descriptor(
		std::vector<std::size_t> extents = { 2, 3 },
		numerical_type data_type = numerical_type::float32
	) const
	{
		return array_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			data_type
		);
	}

	// A contiguous array in host memory holding values, in the order of its
	// indices with the last axis fastest.
	template <typename T>
	array make_host_array(
		const array_descriptor &descriptor,
		const std::vector<T> &values
	) const
	{
		REQUIRE( get_size(descriptor.get_data_type()) == sizeof(T) );
		REQUIRE(
			descriptor.get_layout().compute_storage_requirement() ==
			values.size()
		);

		auto result =
			empty(descriptor, memory_resource_affinity::host, context);
		auto *data = static_cast<T*>(get_host_data(array_ref(result)));
		for (std::size_t i = 0; i < values.size(); ++i)
		{
			data[i] = values[i];
		}
		return result;
	}

	// The array of make_host_array, in the device memory of the context.
	template <typename T>
	array upload(
		const array_descriptor &descriptor,
		const std::vector<T> &values
	) const
	{
		auto host = make_host_array(descriptor, values);
		return to_device(host, context);
	}

	// The values of an array, in the order of its indices with the last axis
	// fastest, wherever it is and whatever its layout.
	template <typename T>
	std::vector<T> download(const_array_ref array) const
	{
		REQUIRE( array.get_storage() != nullptr );
		const auto data_type = array.get_descriptor().get_data_type();
		REQUIRE( get_size(data_type) == sizeof(T) );

		const auto kind = array.get_storage()->get_memory_resource().get_kind();
		if (is_host_accessible(kind))
		{
			return read_host_values<T>(array);
		}

		const auto copy = to_host_copy(array, context);
		return read_host_values<T>(copy);
	}

	execution_context context;

private:
	static execution_context make_context(
		const conformance_environment &environment
	)
	{
		const auto &programs = environment.get_program_service();
		return execution_context(
			device_context(environment.get_session()),
			std::make_shared<conformance_dispatcher>(
				make_eager_dispatcher(programs),
				programs,
				environment.get_unsupported_policy()
			)
		);
	}

	template <typename T>
	static std::vector<T> read_host_values(const_array_ref array)
	{
		const auto &layout = array.get_descriptor().get_layout();
		std::vector<std::size_t> extents;
		std::vector<std::ptrdiff_t> strides;
		layout.get_extents(extents);
		layout.get_strides(strides);

		std::size_t count = 1;
		for (const auto extent : extents)
		{
			count *= extent;
		}

		const auto *data = static_cast<const T*>(get_host_data(array));
		std::vector<T> result;
		result.reserve(count);
		std::vector<std::size_t> index(extents.size(), 0);
		for (std::size_t i = 0; i < count; ++i)
		{
			auto position = layout.get_offset();
			for (std::size_t axis = 0; axis < extents.size(); ++axis)
			{
				position += static_cast<std::ptrdiff_t>(index[axis]) *
					strides[axis];
			}
			result.push_back(data[position]);

			for (auto axis = extents.size(); axis > 0; --axis)
			{
				if (++index[axis - 1] < extents[axis - 1])
				{
					break;
				}
				index[axis - 1] = 0;
			}
		}
		return result;
	}
};

} // namespace rexlib
