// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <hardware/error.hpp>
#include <hardware/event.hpp>
#include <hardware/stream_use_events.hpp>

#include "test_driver.hpp"
#include "test_stream_blocker.hpp"

#include <chrono>
#include <future>
#include <utility>

#include <cuda_runtime.h>

using namespace rexlib;

namespace
{

/// A non-blocking stream of device 0, destroyed with the object.
class use_stream
{
public:
	use_stream()
	{
		REXLIB_CUDA_CHECK(
			cudaStreamCreateWithFlags(&m_stream, cudaStreamNonBlocking)
		);
	}

	use_stream(const use_stream &other) = delete;

	~use_stream()
	{
		cudaStreamDestroy(m_stream);
	}

	use_stream& operator=(const use_stream &other) = delete;

	cudaStream_t get() const noexcept
	{
		return m_stream;
	}

private:
	cudaStream_t m_stream = nullptr;
};

} // anonymous namespace

TEST_CASE(
	"stream_use_events should wait for nothing when no use was recorded",
	"[stream_use_events]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	cuda::stream_use_events uses(0);
	uses.wait();

	// A reservation that is dropped records no use.
	auto use = uses.reserve();
	REQUIRE( use != nullptr );
	use.reset();
	uses.wait();
}

TEST_CASE(
	"stream_use_events should wait for a use until the stream reaches it",
	"[stream_use_events]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const use_stream stream;
	cuda::stream_use_events uses(0);
	auto use = uses.reserve();
	cuda::stream_blocker blocker(stream.get());
	uses.record(stream.get(), std::move(use));

	auto waited = std::async(std::launch::async, [&uses] { uses.wait(); });
	CHECK(
		waited.wait_for(std::chrono::milliseconds(100)) ==
		std::future_status::timeout
	);
	blocker.release();
	waited.get();
}

TEST_CASE(
	"stream_use_events should hand out again the event of a use that is done",
	"[stream_use_events]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const use_stream stream;
	cuda::stream_use_events uses(0);
	auto first = uses.reserve();
	const auto *const event = first.get();
	uses.record(stream.get(), std::move(first));
	REXLIB_CUDA_CHECK( cudaStreamSynchronize(stream.get()) );

	auto second = uses.reserve();
	CHECK( second.get() == event );

	// A use still pending keeps its event: two reservations differ.
	cuda::stream_blocker blocker(stream.get());
	uses.record(stream.get(), std::move(second));
	const auto third = uses.reserve();
	CHECK( third.get() != event );
	blocker.release();
	uses.wait();
}

TEST_CASE(
	"stream_use_events should make another stream wait for a use without "
	"blocking the host",
	"[stream_use_events]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const use_stream using_stream;
	const use_stream waiting_stream;
	cuda::stream_use_events uses(0);
	auto use = uses.reserve();
	cuda::stream_blocker blocker(using_stream.get());
	uses.record(using_stream.get(), std::move(use));

	uses.wait_on(waiting_stream.get());
	cuda::event after(0);
	REXLIB_CUDA_CHECK(
		cudaEventRecord(after.get_handle(), waiting_stream.get())
	);
	CHECK_FALSE( after.is_signaled() );

	blocker.release();
	after.wait();
	CHECK( after.is_signaled() );
}
