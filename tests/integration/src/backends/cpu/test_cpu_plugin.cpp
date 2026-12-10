// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/dispatch/admitted_operands.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/program_service.hpp>
#include <rexlib/core/hardware/command_queue.hpp>
#include <rexlib/core/hardware/device_index.hpp>
#include <rexlib/core/hardware/device_service.hpp>
#include <rexlib/core/hardware/device_session.hpp>
#include <rexlib/core/hardware/memory_allocator.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/core/service_catalog.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/assignment/fill_operation.hpp>

#include <vector>

using namespace rexlib;

TEST_CASE(
	"the CPU plugin of the library registers its program builders at a "
	"catalog",
	"[cpu_plugin][cpu]"
)
{
	service_catalog catalog;
	const auto session =
		catalog.get_service<device_service>()->create_device_session(
			device_index("cpu", 0)
		);
	const auto &host_resource =
		session->get_allocator(memory_resource_affinity::host)
			->get_memory_resource();
	const std::vector<operand_descriptor> outputs {
		operand_descriptor(
			strided_layout(),
			numerical_type::float32,
			&host_resource
		)
	};

	const ops::fill_operation fill(scalar_value(1.0F));
	const auto operands = admitted_operands::admit(
		fill,
		make_span(outputs),
		span<const operand_descriptor>()
	);

	const auto program = catalog.get_service<program_service>()->build(
		fill,
		operands,
		*session->get_default_queue()
	);

	CHECK( program != nullptr );
}

TEST_CASE(
	"the program service of a catalog with the CPU plugin tells which "
	"operands the CPU supports",
	"[cpu_plugin][cpu]"
)
{
	service_catalog catalog;
	const auto session =
		catalog.get_service<device_service>()->create_device_session(
			device_index("cpu", 0)
		);
	const auto &host_resource =
		session->get_allocator(memory_resource_affinity::host)
			->get_memory_resource();
	const auto programs = catalog.get_service<program_service>();
	const ops::fill_operation fill(scalar_value(1.0F));
	auto &queue = *session->get_default_queue();

	SECTION("in host memory")
	{
		const std::vector<operand_descriptor> outputs {
			operand_descriptor(
				strided_layout(),
				numerical_type::float32,
				&host_resource
			)
		};

		CHECK(
			programs->is_supported(
				fill,
				make_span(outputs),
				span<const operand_descriptor>(),
				queue
			)
		);
	}

	SECTION("without memory")
	{
		const std::vector<operand_descriptor> outputs {
			operand_descriptor(strided_layout(), numerical_type::float32)
		};

		CHECK_FALSE(
			programs->is_supported(
				fill,
				make_span(outputs),
				span<const operand_descriptor>(),
				queue
			)
		);
	}
}
