// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <hardware/host_step.hpp>

#include "test_driver.hpp"
#include "test_slow_reader.hpp"
#include "test_stream_blocker.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <vector>

#include <cuda_runtime.h>

using namespace rexlib;

namespace
{

/// What host work did, written from the driver's thread.
class event_log
{
public:
	void record(int event)
	{
		const std::lock_guard<std::mutex> lock(m_mutex);
		m_events.push_back(event);
	}

	std::vector<int> get_events() const
	{
		const std::lock_guard<std::mutex> lock(m_mutex);
		return m_events;
	}

private:
	mutable std::mutex m_mutex;
	std::vector<int> m_events;
};

/// Records that it ran and that it was destroyed, in that order.
class recording_work final
	: public cuda::host_work
{
public:
	recording_work(event_log &log, int id) noexcept
		: m_log(log)
		, m_id(id)
	{
	}

	~recording_work() override
	{
		m_log.record(-m_id);
	}

	void run() noexcept override
	{
		m_log.record(m_id);
	}

private:
	event_log &m_log;
	int m_id;
};

/// Overwrites some integers.
class overwrite_work final
	: public cuda::host_work
{
public:
	overwrite_work(int *values, std::size_t count) noexcept
		: m_values(values)
		, m_count(count)
	{
	}

	void run() noexcept override
	{
		for (std::size_t i = 0; i < m_count; ++i)
		{
			m_values[i] = -1;
		}
	}

private:
	int *m_values;
	std::size_t m_count;
};

/// A stream of its own, destroyed with the test.
class test_stream
{
public:
	test_stream()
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
	cudaStream_t m_stream = nullptr;
};

} // anonymous namespace

TEST_CASE(
	"enqueue_host_step should refuse no work",
	"[host_step]"
)
{
	CHECK_THROWS_AS(
		cuda::enqueue_host_step(nullptr, nullptr),
		std::invalid_argument
	);
}

TEST_CASE(
	"a host step should run its work in the order of the stream, then "
	"destroy it",
	"[host_step]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const test_stream stream;
	event_log log;
	{
		cuda::stream_blocker blocker(stream.get());
		cuda::enqueue_host_step(
			stream.get(),
			std::make_unique<recording_work>(log, 1)
		);
		cuda::enqueue_host_step(
			stream.get(),
			std::make_unique<recording_work>(log, 2)
		);

		// Nothing has run while the stream is held.
		CHECK( log.get_events().empty() );
		blocker.release();
	}
	REQUIRE( cudaStreamSynchronize(stream.get()) == cudaSuccess );

	CHECK( log.get_events() == std::vector<int>{ 1, -1, 2, -2 } );
}

TEST_CASE(
	"a host step should wait for a kernel still reading the memory it writes",
	"[host_step]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	// Page locked memory as the plugin allocates it, reached by the kernel
	// through its host pointer.
	constexpr std::size_t count = 64;
	int *values = nullptr;
	REQUIRE(
		cudaHostAlloc(
			reinterpret_cast<void**>(&values),
			count * sizeof(int),
			cudaHostAllocPortable
		) == cudaSuccess
	);
	std::int64_t *sum = nullptr;
	REQUIRE(
		cudaMalloc(reinterpret_cast<void**>(&sum), sizeof(*sum)) ==
		cudaSuccess
	);
	for (std::size_t i = 0; i < count; ++i)
	{
		values[i] = 1;
	}

	const test_stream stream;
	cuda::issue_slow_sum(stream.get(), values, count, sum);
	cuda::enqueue_host_step(
		stream.get(),
		std::make_unique<overwrite_work>(values, count)
	);
	std::int64_t seen = 0;
	REQUIRE(
		cudaMemcpyAsync(
			&seen,
			sum,
			sizeof(seen),
			cudaMemcpyDeviceToHost,
			stream.get()
		) == cudaSuccess
	);
	REQUIRE( cudaStreamSynchronize(stream.get()) == cudaSuccess );
	cuda::observe_finished_host_steps();

	CHECK( seen == static_cast<std::int64_t>(count) );
	CHECK( values[0] == -1 );

	cudaFree(sum);
	cudaFreeHost(values);
}
