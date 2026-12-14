// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <em/skeletons/central_slice/prepared_volumes.hpp>
#include <hardware/error.hpp>

#include "../../../hardware/test_driver.hpp"

#include <cstddef>
#include <stdexcept>
#include <vector>

#include <cuda_runtime.h>

using namespace rexlib;

namespace
{

const cuda::prepared_volumes_source two_volumes{
	2,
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
	"extent and type, and make them again otherwise",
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
		2,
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
