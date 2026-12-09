// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include "test_fixture.hpp"
#include "test_views.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/transfer.hpp>

#include <cstddef>
#include <cstring>
#include <vector>

using namespace rexlib;

TEST_CASE(
	"fill should set the elements a view reaches, in page locked and in "
	"device memory",
	"[cuda][fill]"
)
{
	cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto type_index = GENERATE(
		range(std::size_t(0), static_cast<std::size_t>(numerical_type::count))
	);
	const auto affinity = GENERATE(
		memory_resource_affinity::host,
		memory_resource_affinity::device
	);
	const auto type = static_cast<numerical_type>(type_index);
	const auto element_size = get_size(type);
	const scalar_value value(3);
	INFO( to_string(type) );
	INFO( (affinity == memory_resource_affinity::host ? "host" : "device") );

	// The bytes the CPU writes for the same value.
	const auto reference = full(
		cuda::make_descriptor({}, type),
		memory_resource_affinity::host,
		value,
		fixture.get_cpu_context()
	);
	const auto *expected = static_cast<const unsigned char*>(
		get_host_data(reference)
	);
	const std::vector<unsigned char> zero(element_size, 0);

	for (auto &test : cuda::make_view_cases())
	{
		INFO( test.name );

		auto base = zeros(
			cuda::make_descriptor(test.extents, type),
			affinity,
			fixture.get_context()
		);
		const auto count = base.get_descriptor().get_layout()
			.compute_element_count();

		auto view = test.make_view(base);
		fill(view, value, fixture.get_context());

		const auto marks =
			cuda::mark_elements(view.get_descriptor().get_layout(), count);
		// Device memory is read back through a copy into host memory.
		auto readable = to_host(base, fixture.get_context());
		const auto *data = static_cast<const unsigned char*>(
			get_host_data(const_array_ref(readable))
		);
		// The first element that is wrong, if any.
		std::size_t wrong = count;
		for (std::size_t i = 0; i < count && wrong == count; ++i)
		{
			const auto *wanted = marks[i] ? expected : zero.data();
			if (std::memcmp(data + i * element_size, wanted, element_size) != 0)
			{
				wrong = i;
			}
		}
		CHECK( wrong == count );
	}
}
