// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/backends/cpu/hardware/cpu_device_session.hpp>

#include <backends/cpu/hardware/cpu_device_backend.hpp>

#include <rexlib/backends/cpu/hardware/cpu_device.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/hardware/device_session.hpp>

#include <memory>
#include <stdexcept>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

const cpu_device& get_cpu_device(const device_session &session)
{
	const auto *dev = dynamic_cast<const cpu_device*>(
		session.get_device().get()
	);
	REQUIRE( dev != nullptr );
	return *dev;
}

} // namespace

TEST_CASE(
	"create_cpu_device_session should run programs over the threads it is "
	"given",
	"[create_cpu_device_session]"
)
{
	const std::size_t thread_count = GENERATE(1, 2, 5);

	const auto session = create_cpu_device_session(thread_count);

	REQUIRE( session != nullptr );
	CHECK(
		get_cpu_device(*session).get_thread_pool()->get_size() ==
		thread_count
	);
}

TEST_CASE(
	"create_cpu_device_session should run programs over the default threads "
	"when given no count",
	"[create_cpu_device_session]"
)
{
	const auto session = create_cpu_device_session();

	REQUIRE( session != nullptr );
	CHECK(
		get_cpu_device(*session).get_thread_pool()->get_size() ==
		thread_pool::get_default_worker_count() + 1
	);
}

TEST_CASE(
	"create_cpu_device_session should throw when given no thread",
	"[create_cpu_device_session]"
)
{
	CHECK_THROWS_MATCHES(
		create_cpu_device_session(0),
		std::invalid_argument,
		Catch::Matchers::Message("A device needs at least one thread")
	);
}

TEST_CASE(
	"create_cpu_device_session should describe the device as its backend does",
	"[create_cpu_device_session]"
)
{
	cpu_device_backend backend;
	device_properties expected;
	REQUIRE( backend.get_device_properties(0, expected) );

	const auto session = create_cpu_device_session(1);
	const auto &properties = session->get_properties();

	CHECK( properties.get_type() == expected.get_type() );
	CHECK( properties.get_name() == expected.get_name() );
	CHECK(
		properties.get_physical_location() ==
		expected.get_physical_location()
	);
	CHECK(
		properties.get_total_memory_bytes() ==
		expected.get_total_memory_bytes()
	);
	CHECK(
		properties.get_optimal_data_alignment() ==
		expected.get_optimal_data_alignment()
	);
}

TEST_CASE(
	"create_cpu_device_session should create a new session on each call",
	"[create_cpu_device_session]"
)
{
	const auto session_a = create_cpu_device_session(1);
	const auto session_b = create_cpu_device_session(1);

	CHECK( session_a != session_b );
	CHECK( session_a->get_device() != session_b->get_device() );
}
