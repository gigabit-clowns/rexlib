// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <hardware/device_table.hpp>
#include <hardware/error.hpp>
#include <hardware/event.hpp>

#include "test_driver.hpp"
#include "test_slow_reader.hpp"
#include "test_stream_blocker.hpp"

#include <chrono>
#include <cstdint>
#include <future>
#include <memory>
#include <numeric>
#include <utility>
#include <vector>

#include <cuda_runtime.h>

using namespace rexlib;

TEST_CASE(
	"a device_table should hold its values on its device",
	"[device_table]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	std::vector<double> values(1000);
	std::iota(values.begin(), values.end(), -3.5);
	const cuda::device_table table(
		0,
		values.data(),
		values.size() * sizeof(double)
	);

	CHECK( table.get_ordinal() == 0 );
	CHECK( table.get_size() == values.size() * sizeof(double) );
	REQUIRE( table.get_data() != nullptr );
	std::vector<double> read(values.size());
	REXLIB_CUDA_CHECK(
		cudaMemcpy(
			read.data(),
			table.get_data(),
			table.get_size(),
			cudaMemcpyDeviceToHost
		)
	);
	CHECK( read == values );
}

TEST_CASE(
	"a device_table of no values should hold no memory",
	"[device_table]"
)
{
	const cuda::device_table table(0, nullptr, 0);

	CHECK( table.get_size() == 0 );
	CHECK( table.get_data() == nullptr );
}

TEST_CASE(
	"a device_table should outlive the reads recorded on it",
	"[device_table]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	cudaStream_t stream = nullptr;
	REXLIB_CUDA_CHECK(
		cudaStreamCreateWithFlags(&stream, cudaStreamNonBlocking)
	);
	std::int64_t *sum = nullptr;
	REXLIB_CUDA_CHECK( cudaMalloc(&sum, sizeof(std::int64_t)) );

	const std::vector<int> values(4096, 3);
	auto table = std::make_unique<cuda::device_table>(
		0,
		values.data(),
		values.size() * sizeof(int)
	);

	auto use = table->reserve_use();

	// The read is issued before the stream is held: a launch behind a held
	// stream may wait for it, under compute-sanitizer always. The use is
	// recorded behind the hold, so the destructor has to wait for it.
	cuda::issue_slow_sum(
		stream,
		static_cast<const int*>(table->get_data()),
		values.size(),
		sum
	);
	cuda::stream_blocker blocker(stream);
	table->record_use(stream, std::move(use));

	// The use is not complete while the stream is held, so the destructor
	// waits.
	auto destroyed = std::async(
		std::launch::async,
		[&table] { table.reset(); }
	);
	CHECK(
		destroyed.wait_for(std::chrono::milliseconds(100)) ==
		std::future_status::timeout
	);
	blocker.release();
	destroyed.get();

	std::int64_t read = 0;
	REXLIB_CUDA_CHECK( cudaStreamSynchronize(stream) );
	REXLIB_CUDA_CHECK(
		cudaMemcpy(&read, sum, sizeof(read), cudaMemcpyDeviceToHost)
	);
	CHECK( read == 3 * 4096 );
	REXLIB_CUDA_CHECK( cudaFree(sum) );
	REXLIB_CUDA_CHECK( cudaStreamDestroy(stream) );
}
