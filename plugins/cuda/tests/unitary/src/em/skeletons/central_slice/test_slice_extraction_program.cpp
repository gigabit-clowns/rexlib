// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <cuda_plugin.hpp>
#include <em/skeletons/central_slice/prepared_volumes.hpp>

#include "../../../hardware/test_driver.hpp"

#include <rexlib/core/dispatch/dispatcher.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/dispatch/program_service.hpp>
#include <rexlib/core/hardware/device_context.hpp>
#include <rexlib/core/hardware/device_index.hpp>
#include <rexlib/core/hardware/device_service.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/service_catalog.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/functional/projection.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/transfer.hpp>

#include <complex>
#include <cstddef>
#include <vector>

using namespace rexlib;

namespace
{

constexpr std::size_t extent = 8;

/// A device context of the plugin, through an eager dispatcher, which keeps
/// the prepared volumes in a program cache of its own.
class extraction_context
{
public:
	extraction_context()
		: m_catalog()
		, m_context(make_context(m_catalog))
	{
	}

	const execution_context& get() const noexcept
	{
		return m_context;
	}

private:
	service_catalog m_catalog;
	execution_context m_context;

	static execution_context make_context(service_catalog &catalog)
	{
		cuda::cuda_plugin().register_at(catalog);
		return execution_context(
			device_context(
				catalog.get_service<device_service>()->create_device_session(
					device_index("cuda", 0)
				)
			),
			make_eager_dispatcher(catalog.get_service<program_service>())
		);
	}
};

/// An array on the device, made by an operation, so that its contents are
/// known.
array make_ones(
	const std::vector<std::size_t> &extents,
	numerical_type type,
	const execution_context &context
)
{
	return ones(
		make_contiguous_array_descriptor(make_span(extents), type),
		memory_resource_affinity::device,
		context
	);
}

/// The slices of an extraction, on the host.
std::vector<std::complex<float>> extract(
	const array &volume,
	const array &transforms,
	const array &radial,
	const em::gridding_window &window,
	const execution_context &context
)
{
	const auto slices = to_host_copy(
		em::extract_slices(
			volume,
			transforms,
			radial,
			extent,
			window,
			context
		),
		context
	);
	const auto *data = static_cast<const std::complex<float>*>(
		get_host_data(const_array_ref(slices))
	);
	return std::vector<std::complex<float>>(
		data,
		data + extent * (extent / 2 + 1)
	);
}

} // anonymous namespace

/// Write a value over every element of a volume, by a command.
void fill_volume(
	array &volume,
	std::complex<float> value,
	const execution_context &context
)
{
	static_cast<void>(
		full(
			volume.get_descriptor(),
			memory_resource_affinity::device,
			value,
			context,
			&volume
		)
	);
}

TEST_CASE(
	"extract_slices should prepare a volume once while nothing writes it, "
	"for every window",
	"[slice_extraction_program]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const extraction_context context;
	const auto &on_device = context.get();
	auto volume = make_ones(
		{ extent, extent, extent / 2 + 1 },
		numerical_type::complex_float32,
		on_device
	);
	// A transform of 0 reads every sample at the origin.
	const auto transforms = zeros(
		make_contiguous_array_descriptor(
			make_span(std::vector<std::size_t>{ 3, 4 }),
			numerical_type::float32
		),
		memory_resource_affinity::device,
		on_device
	);
	const auto radial = make_ones(
		{ extent / 2 + 1 },
		numerical_type::float32,
		on_device
	);
	const auto linear = em::gridding_window::linear();
	const auto kaiser_bessel = em::gridding_window::kaiser_bessel(2.0, 9.0);
	const auto get_fills = &cuda::prepared_volumes::get_total_fill_count;

	const auto first = get_fills();
	const auto ones = extract(volume, transforms, radial, linear, on_device);
	CHECK( extract(volume, transforms, radial, linear, on_device) == ones );
	CHECK( extract(volume, transforms, radial, linear, on_device) == ones );
	CHECK( get_fills() - first == 1 );

	// Another window reads the volumes as they are kept.
	const auto kept =
		extract(volume, transforms, radial, kaiser_bessel, on_device);
	CHECK( get_fills() - first == 1 );

	// A command writes the volume, the same values: it is prepared again,
	// and read as it was kept.
	fill_volume(volume, std::complex<float>(1.0F, 0.0F), on_device);
	CHECK(
		extract(volume, transforms, radial, kaiser_bessel, on_device) == kept
	);
	CHECK( get_fills() - first == 2 );

	// Other values, prepared again.
	fill_volume(volume, std::complex<float>(2.0F, 0.0F), on_device);
	const auto twos = extract(volume, transforms, radial, linear, on_device);
	CHECK( get_fills() - first == 3 );
	REQUIRE( twos.size() == ones.size() );
	for (std::size_t i = 0; i < ones.size(); ++i)
	{
		INFO( i );
		CHECK( twos[i] == 2.0F * ones[i] );
	}
}
