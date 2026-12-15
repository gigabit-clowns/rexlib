// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <em/skeletons/central_slice/prepared_volumes.hpp>
#include <hardware/error.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include "../../../hardware/test_driver.hpp"

#include <cstddef>
#include <stdexcept>
#include <vector>

#include <cuda_runtime.h>

using namespace rexlib;

namespace
{

/// Two volumes of an operand whose contents are not known, which the
/// volumes never hold.
const cuda::prepared_volumes_source two_volumes{
	operand_descriptor(),
	{ 0, 4096 },
	8,
	numerical_type::complex_float32
};

/// The textures a read is handed, copied back from the device.
std::vector<cudaTextureObject_t> copy_textures(
	const cudaTextureObject_t *textures,
	std::size_t count
)
{
	std::vector<cudaTextureObject_t> result(count);
	REXLIB_CUDA_CHECK(
		cudaMemcpy(
			result.data(),
			textures,
			count * sizeof(cudaTextureObject_t),
			cudaMemcpyDeviceToHost
		)
	);
	return result;
}

/// A stream that does not synchronize with the legacy default stream.
class test_stream
{
public:
	test_stream()
	{
		REXLIB_CUDA_CHECK(
			cudaStreamCreateWithFlags(&m_stream, cudaStreamNonBlocking)
		);
	}

	~test_stream()
	{
		cudaStreamDestroy(m_stream);
	}

	test_stream(const test_stream&) = delete;
	test_stream &operator=(const test_stream&) = delete;

	cudaStream_t get() const noexcept
	{
		return m_stream;
	}

private:
	cudaStream_t m_stream = nullptr;
};

/// An event that records its time.
class timing_event
{
public:
	timing_event()
	{
		REXLIB_CUDA_CHECK( cudaEventCreate(&m_event) );
	}

	~timing_event()
	{
		cudaEventDestroy(m_event);
	}

	timing_event(const timing_event&) = delete;
	timing_event &operator=(const timing_event&) = delete;

	cudaEvent_t get() const noexcept
	{
		return m_event;
	}

private:
	cudaEvent_t m_event = nullptr;
};

/// Device memory to keep a stream busy with.
class busy_buffer
{
public:
	explicit busy_buffer(std::size_t size)
		: m_size(size)
	{
		REXLIB_CUDA_CHECK( cudaMalloc(&m_data, size) );
	}

	~busy_buffer()
	{
		cudaFree(m_data);
	}

	busy_buffer(const busy_buffer&) = delete;
	busy_buffer &operator=(const busy_buffer&) = delete;

	/// Issue writes over the whole buffer, some milliseconds of them.
	void keep_busy(cudaStream_t stream, int count) const
	{
		for (int i = 0; i < count; ++i)
		{
			REXLIB_CUDA_CHECK( cudaMemsetAsync(m_data, i, m_size, stream) );
		}
	}

private:
	void *m_data = nullptr;
	std::size_t m_size;
};

} // anonymous namespace

TEST_CASE(
	"prepared_volumes should fill every volume and then read them",
	"[prepared_volumes]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	cuda::prepared_volumes volumes(0);
	std::vector<std::size_t> filled;
	std::vector<cudaSurfaceObject_t> surfaces;
	std::vector<cudaTextureObject_t> textures;

	volumes.read(
		two_volumes,
		nullptr,
		[&] (std::size_t volume, cudaSurfaceObject_t surface)
		{
			filled.push_back(volume);
			surfaces.push_back(surface);
		},
		[&] (const cudaTextureObject_t *table)
		{
			textures = copy_textures(table, 4);
		}
	);

	CHECK( filled == std::vector<std::size_t>{ 0, 1 } );
	CHECK( surfaces[0] != surfaces[1] );
	REQUIRE( textures.size() == 4 );
	// A point and a linear texture per volume.
	CHECK( textures[0] != 0 );
	CHECK( textures[1] != 0 );
	CHECK( textures[2] != 0 );
	CHECK( textures[3] != 0 );
	CHECK( volumes.get_fill_count() == 1 );
}

TEST_CASE(
	"prepared_volumes should keep the arrays of volumes of the same count, "
	"extent and type, fill them again when nothing is known of their "
	"operand, and make them again otherwise",
	"[prepared_volumes]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	cuda::prepared_volumes volumes(0);
	std::vector<cudaSurfaceObject_t> surfaces;
	const auto fill = [&] (std::size_t, cudaSurfaceObject_t surface)
	{
		surfaces.push_back(surface);
	};
	const auto read = [] (const cudaTextureObject_t*) {};

	volumes.read(two_volumes, nullptr, fill, read);
	volumes.read(two_volumes, nullptr, fill, read);
	REQUIRE( surfaces.size() == 4 );
	CHECK( surfaces[2] == surfaces[0] );
	CHECK( surfaces[3] == surfaces[1] );
	CHECK( volumes.get_fill_count() == 2 );

	const cuda::prepared_volumes_source twice{
		operand_descriptor(),
		{ 0, 8192 },
		8,
		numerical_type::complex_float64
	};
	std::vector<cudaTextureObject_t> textures;
	volumes.read(
		twice,
		nullptr,
		fill,
		[&] (const cudaTextureObject_t *table)
		{
			textures = copy_textures(table, 4);
		}
	);
	REQUIRE( surfaces.size() == 6 );
	REQUIRE( textures.size() == 4 );
	CHECK( textures[1] == 0 );
	CHECK( textures[3] == 0 );
	CHECK( volumes.get_fill_count() == 3 );
}

TEST_CASE(
	"prepared_volumes should fill again after a fill or a read that threw",
	"[prepared_volumes]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	cuda::prepared_volumes volumes(0);
	std::size_t reads = 0;
	const auto read = [&] (const cudaTextureObject_t*) { ++reads; };

	CHECK_THROWS_AS(
		volumes.read(
			two_volumes,
			nullptr,
			[] (std::size_t volume, cudaSurfaceObject_t)
			{
				if (volume == 1)
				{
					throw std::runtime_error("fill");
				}
			},
			read
		),
		std::runtime_error
	);
	CHECK( reads == 0 );
	CHECK( volumes.get_fill_count() == 1 );

	CHECK_THROWS_AS(
		volumes.read(
			two_volumes,
			nullptr,
			[] (std::size_t, cudaSurfaceObject_t) {},
			[] (const cudaTextureObject_t*)
			{
				throw std::runtime_error("read");
			}
		),
		std::runtime_error
	);
	CHECK( volumes.get_fill_count() == 2 );

	std::size_t filled = 0;
	volumes.read(
		two_volumes,
		nullptr,
		[&] (std::size_t, cudaSurfaceObject_t) { ++filled; },
		read
	);
	CHECK( filled == 2 );
	CHECK( reads == 1 );
	CHECK( volumes.get_fill_count() == 3 );
}

TEST_CASE(
	"prepared_volumes should refuse a read on another device",
	"[prepared_volumes]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	int count = 0;
	REXLIB_CUDA_CHECK( cudaGetDeviceCount(&count) );
	cuda::prepared_volumes volumes(count);

	CHECK_THROWS_AS(
		volumes.read(
			two_volumes,
			nullptr,
			[] (std::size_t, cudaSurfaceObject_t) {},
			[] (const cudaTextureObject_t*) {}
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"prepared_volumes_key should name a device",
	"[prepared_volumes]"
)
{
	const cuda::prepared_volumes_key first(0);
	const cuda::prepared_volumes_key same(0);
	const cuda::prepared_volumes_key other(1);

	CHECK( first.equals(same) );
	CHECK( first.hash() == same.hash() );
	CHECK_FALSE( first.equals(other) );
}

TEST_CASE(
	"prepared_volumes should fill on a stream only after the reads issued "
	"on another",
	"[prepared_volumes]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	cuda::prepared_volumes volumes(0);
	const test_stream first;
	const test_stream second;
	const busy_buffer buffer(std::size_t(64) << 20);
	const timing_event read_end;
	const timing_event fill_start;

	// A read that keeps its stream busy for some milliseconds.
	volumes.read(
		two_volumes,
		first.get(),
		[] (std::size_t, cudaSurfaceObject_t) {},
		[&] (const cudaTextureObject_t*)
		{
			buffer.keep_busy(first.get(), 32);
			REXLIB_CUDA_CHECK( cudaEventRecord(read_end.get(), first.get()) );
		}
	);
	// A fill on an idle stream, which rewrites what that read reads.
	volumes.read(
		two_volumes,
		second.get(),
		[&] (std::size_t volume, cudaSurfaceObject_t)
		{
			if (volume == 0)
			{
				REXLIB_CUDA_CHECK(
					cudaEventRecord(fill_start.get(), second.get())
				);
			}
		},
		[] (const cudaTextureObject_t*) {}
	);
	REXLIB_CUDA_CHECK( cudaStreamSynchronize(first.get()) );
	REXLIB_CUDA_CHECK( cudaStreamSynchronize(second.get()) );

	float milliseconds = 0.0F;
	REXLIB_CUDA_CHECK(
		cudaEventElapsedTime(&milliseconds, read_end.get(), fill_start.get())
	);
	CHECK( milliseconds >= 0.0F );
}
