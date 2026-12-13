// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <libraries/cufft/fft/cufft_plan.hpp>

#include "../../../hardware/test_driver.hpp"
#include "../../../hardware/test_stream_blocker.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/ops/fourier/fourier_normalization.hpp>

#include <array>
#include <atomic>
#include <chrono>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <thread>
#include <vector>

#include <cuda_runtime.h>

using namespace rexlib;
using cuda::cufft_plan;
using cuda::fourier_side_geometry;
using cuda::fourier_transform_geometry;

namespace
{

using embed_type = std::array<std::int64_t, 3>;
using complex_type = std::complex<float>;

/// Long enough for cuFFT to ask for a work area (16 MB on an RTX A500).
constexpr std::int64_t length = std::int64_t(1) << 20;

fourier_transform_geometry make_line_geometry()
{
	const fourier_side_geometry side(embed_type{{ length, 1, 1 }}, 1, length);
	return fourier_transform_geometry(
		1,
		embed_type{{ length, 1, 1 }},
		1,
		side,
		side
	);
}

/// Device memory that frees itself.
class device_memory
{
public:
	explicit device_memory(std::size_t size)
		: m_data(nullptr)
	{
		if (size != 0 && cudaMalloc(&m_data, size) != cudaSuccess)
		{
			throw std::bad_alloc();
		}
	}
	device_memory(const device_memory &other) = delete;
	device_memory(device_memory &&other) = delete;
	~device_memory()
	{
		cudaFree(m_data);
	}

	device_memory& operator=(const device_memory &other) = delete;
	device_memory& operator=(device_memory &&other) = delete;

	void* get() const noexcept
	{
		return m_data;
	}

private:
	void *m_data;
};

/// A stream that is destroyed with it.
class test_stream
{
public:
	test_stream()
		: m_stream(nullptr)
	{
		REQUIRE(
			cudaStreamCreateWithFlags(&m_stream, cudaStreamNonBlocking) ==
				cudaSuccess
		);
	}
	test_stream(const test_stream &other) = delete;
	test_stream(test_stream &&other) = delete;
	~test_stream()
	{
		cudaStreamDestroy(m_stream);
	}

	test_stream& operator=(const test_stream &other) = delete;
	test_stream& operator=(test_stream &&other) = delete;

	cudaStream_t get() const noexcept
	{
		return m_stream;
	}

private:
	cudaStream_t m_stream;
};

/// An impulse at the origin, whose transform is one everywhere.
void upload_impulse(const device_memory &signal)
{
	std::vector<complex_type> values(static_cast<std::size_t>(length));
	values[0] = complex_type(1.0F, 0.0F);
	REQUIRE(
		cudaMemcpy(
			signal.get(),
			values.data(),
			values.size() * sizeof(complex_type),
			cudaMemcpyHostToDevice
		) == cudaSuccess
	);
}

bool is_flat_spectrum(const device_memory &spectrum)
{
	std::vector<complex_type> values(static_cast<std::size_t>(length));
	REQUIRE(
		cudaMemcpy(
			values.data(),
			spectrum.get(),
			values.size() * sizeof(complex_type),
			cudaMemcpyDeviceToHost
		) == cudaSuccess
	);
	// Each coefficient sums one product, but which roundings cuFFT's passes
	// take is its own business.
	for (const auto value : values)
	{
		if (std::abs(value - complex_type(1.0F, 0.0F)) > 1e-5F)
		{
			return false;
		}
	}
	return true;
}

} // anonymous namespace

TEST_CASE(
	"a cufft_plan should only plan complex transforms",
	"[cufft_plan]"
)
{
	CHECK_THROWS_AS(
		cufft_plan(make_line_geometry(), numerical_type::float32, 0),
		std::invalid_argument
	);
}

TEST_CASE(
	"a cufft_plan should issue transforms on several streams, each with its "
	"own work area",
	"[cufft_plan]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const cufft_plan plan(
		make_line_geometry(),
		numerical_type::complex_float32,
		0
	);
	REQUIRE( plan.get_work_size() != 0 );

	const auto bytes = static_cast<std::size_t>(length) * sizeof(complex_type);
	const device_memory signal(bytes);
	const device_memory first(bytes);
	const device_memory second(bytes);
	const device_memory first_work(plan.get_work_size());
	const device_memory second_work(plan.get_work_size());
	upload_impulse(signal);

	const test_stream blocked;
	const test_stream free;
	cuda::stream_blocker blocker(blocked.get());

	// The transform of the blocked stream waits behind the blocker while
	// the plan is pointed at another stream and work area.
	plan.execute(
		ops::fourier_direction::forward,
		first.get(),
		signal.get(),
		first_work.get(),
		blocked.get()
	);
	plan.execute(
		ops::fourier_direction::forward,
		second.get(),
		signal.get(),
		second_work.get(),
		free.get()
	);
	REQUIRE( cudaStreamSynchronize(free.get()) == cudaSuccess );
	CHECK( cudaStreamQuery(blocked.get()) == cudaErrorNotReady );
	CHECK( is_flat_spectrum(second) );

	blocker.release();
	REQUIRE( cudaStreamSynchronize(blocked.get()) == cudaSuccess );
	CHECK( is_flat_spectrum(first) );
}

TEST_CASE(
	"a cufft_plan should wait for the transforms issued through it when it "
	"is destroyed",
	"[cufft_plan]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	auto plan = std::make_unique<cufft_plan>(
		make_line_geometry(),
		numerical_type::complex_float32,
		0
	);
	const auto bytes = static_cast<std::size_t>(length) * sizeof(complex_type);
	const device_memory signal(bytes);
	const device_memory spectrum(bytes);
	const device_memory work(plan->get_work_size());
	upload_impulse(signal);

	const test_stream stream;
	cuda::stream_blocker blocker(stream.get());
	plan->execute(
		ops::fourier_direction::forward,
		spectrum.get(),
		signal.get(),
		work.get(),
		stream.get()
	);

	std::atomic<bool> destroyed(false);
	std::thread destroyer(
		[&plan, &destroyed]()
		{
			plan.reset();
			destroyed = true;
		}
	);
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
	CHECK_FALSE( destroyed );

	blocker.release();
	destroyer.join();
	CHECK( destroyed );
	REQUIRE( cudaStreamSynchronize(stream.get()) == cudaSuccess );
	CHECK( is_flat_spectrum(spectrum) );
}
