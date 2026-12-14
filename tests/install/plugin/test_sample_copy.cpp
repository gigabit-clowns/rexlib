// SPDX-License-Identifier: GPL-3.0-only

#include "sample_packed_input.hpp"
#include "sample_plugin.hpp"

#include <rexlib/core/dispatch/dispatcher.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/dispatch/program_service.hpp>
#include <rexlib/core/hardware/device_context.hpp>
#include <rexlib/core/hardware/device_index.hpp>
#include <rexlib/core/hardware/device_service.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/service_catalog.hpp>
#include <rexlib/functional/creation.hpp>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>

// Checks that the copy program of the sample backend packs its source once
// for as long as nothing writes it, and again after something does. The
// arrays are made by arange on the sample device: the library knows the
// contents of an array only while it alone writes it.

namespace
{

bool holds_sequence(rexlib::const_array_ref values, std::int32_t first)
{
	const auto *elements =
		static_cast<const std::int32_t*>(rexlib::get_host_data(values));
	for (std::int32_t i = 0; i < 5; ++i)
	{
		if (elements[i] != first + i)
		{
			return false;
		}
	}
	return true;
}

bool check(bool condition, const char *message)
{
	if (!condition)
	{
		std::cerr << message << "\n";
	}
	return condition;
}

int run()
{
	rexlib::service_catalog catalog;
	sample::sample_plugin().register_at(catalog);

	const auto devices = catalog.get_service<rexlib::device_service>();
	const auto programs = catalog.get_service<rexlib::program_service>();
	const rexlib::execution_context context(
		rexlib::device_context(
			devices->create_device_session(rexlib::device_index("sample", 0))
		),
		rexlib::make_eager_dispatcher(programs)
	);

	auto source = rexlib::arange(
		5,
		rexlib::numerical_type::int32,
		rexlib::memory_resource_affinity::host,
		context
	);
	const auto get_count = &sample::sample_packed_input::get_packing_count;

	bool passed = true;
	for (std::size_t i = 0; i < 3; ++i)
	{
		const auto result = rexlib::copy(source, context);
		passed &= check(holds_sequence(result, 0), "A copy is wrong.");
	}
	passed &= check(
		get_count() == 1,
		"The source was not packed once over three copies."
	);

	// A command writes the source: the next copy packs it again.
	static_cast<void>(
		rexlib::arange(
			10,
			15,
			rexlib::numerical_type::int32,
			rexlib::memory_resource_affinity::host,
			context,
			&source
		)
	);
	for (std::size_t i = 0; i < 3; ++i)
	{
		const auto result = rexlib::copy(source, context);
		passed &= check(
			holds_sequence(result, 10),
			"A copy of the rewritten source is wrong."
		);
	}
	passed &= check(
		get_count() == 2,
		"The rewritten source was not packed once more."
	);

	// Handed out to be written: nothing packed is kept from now on.
	auto *elements = static_cast<std::int32_t*>(
		rexlib::get_host_data(rexlib::array_ref(source))
	);
	for (std::int32_t i = 0; i < 5; ++i)
	{
		elements[i] = 20 + i;
		const auto result = rexlib::copy(source, context);
		const auto *copied = static_cast<const std::int32_t*>(
			rexlib::get_host_data(rexlib::const_array_ref(result))
		);
		passed &= check(
			copied[i] == 20 + i,
			"A copy missed a write made through the host."
		);
	}
	passed &= check(
		get_count() == 7,
		"A source the host writes was not packed at every copy."
	);

	return passed ? 0 : 1;
}

} // anonymous namespace

int main()
{
	try
	{
		return run();
	}
	catch (const std::exception &error)
	{
		std::cerr << error.what() << "\n";
		return 1;
	}
}
