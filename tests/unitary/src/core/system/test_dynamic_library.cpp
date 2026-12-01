// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/tests/assets.hpp>

#include <rexlib/core/system/dynamic_library.hpp>
#include <rexlib/core/exceptions/dynamic_library_error.hpp>
#include <rexlib/core/plugin_compatibility.hpp>
#include <rexlib/core/platform/operating_system.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <string>
#include <utility>

using namespace rexlib;

TEST_CASE( "open a dynamic library", "[dynamic_library]" )
{
	dynamic_library dl(get_mock_plugin_path("dummy-plugin"));

	REQUIRE( dl.is_open() );
	REQUIRE( dl.get_symbol("lorem_ipsum") == nullptr );

	const auto *symbol = dl.get_symbol("rexlib_get_plugin");
	CHECK( symbol != nullptr );
}

TEST_CASE(
	"dynamic_library::release should leave the library loaded after the "
	"object is destroyed",
	"[dynamic_library]"
)
{
	using get_compatibility_type = const plugin_compatibility* (*)();
	get_compatibility_type get_compatibility = nullptr;
	{
		dynamic_library library(get_mock_plugin_path("dummy-plugin"));
		get_compatibility = reinterpret_cast<get_compatibility_type>(
			library.get_symbol("rexlib_get_plugin_compatibility")
		);
		REQUIRE( get_compatibility != nullptr );

		library.release();

		CHECK_FALSE( library.is_open() );
	}

	CHECK( get_compatibility()->size == sizeof(plugin_compatibility) );
}

TEST_CASE( "default construct dynamic_library", "[dynamic_library]" )
{
	dynamic_library lib;
	CHECK( lib.is_open() == false );
	CHECK( lib.get_symbol("rexlib_get_plugin") == nullptr );
}

TEST_CASE(
	"dynamic_library::release should do nothing when no library is open",
	"[dynamic_library]"
)
{
	dynamic_library lib;
	lib.release();
	CHECK_FALSE( lib.is_open() );
}

TEST_CASE( "open a dynamic library from a C string", "[dynamic_library]" )
{
	const auto path = get_mock_plugin_path("dummy-plugin");

	dynamic_library constructed(path.c_str());
	CHECK( constructed.is_open() );

	dynamic_library opened;
	opened.open(path.c_str());
	CHECK( opened.is_open() );
}

TEST_CASE(
	"dynamic_library::open should replace the open library",
	"[dynamic_library]"
)
{
	dynamic_library lib(get_mock_plugin_path("dummy-plugin"));
	lib.open(get_mock_plugin_path("dummy-plugin"));
	CHECK( lib.get_symbol("rexlib_get_plugin") != nullptr );
}

TEST_CASE(
	"dynamic_library::close should unload the library",
	"[dynamic_library]"
)
{
	dynamic_library lib(get_mock_plugin_path("dummy-plugin"));
	lib.close();
	CHECK_FALSE( lib.is_open() );
	CHECK( lib.get_symbol("rexlib_get_plugin") == nullptr );
}

TEST_CASE( "move construct a dynamic_library", "[dynamic_library]" )
{
	dynamic_library source(get_mock_plugin_path("dummy-plugin"));

	dynamic_library destination(std::move(source));

	CHECK( destination.is_open() );
	CHECK( destination.get_symbol("rexlib_get_plugin") != nullptr );
}

TEST_CASE( "move assign a dynamic_library", "[dynamic_library]" )
{
	dynamic_library source(get_mock_plugin_path("dummy-plugin"));
	dynamic_library destination;

	destination = std::move(source);

	CHECK( destination.is_open() );
	CHECK( destination.get_symbol("rexlib_get_plugin") != nullptr );
}

TEST_CASE( "swap two dynamic_library objects", "[dynamic_library]" )
{
	dynamic_library open(get_mock_plugin_path("dummy-plugin"));
	dynamic_library closed;

	SECTION( "with the member function" )
	{
		open.swap(closed);
	}
	SECTION( "with the free function" )
	{
		swap(open, closed);
	}

	CHECK_FALSE( open.is_open() );
	CHECK( closed.is_open() );
	CHECK( closed.get_symbol("rexlib_get_plugin") != nullptr );
}

TEST_CASE(
	"open a dynamic library whose path is not ASCII",
	"[dynamic_library]"
)
{
	const auto path = get_non_ascii_test_plugin_directory() +
		get_path_separator() + get_mock_plugin_file_name("dummy-plugin");
	dynamic_library dl(path);
	REQUIRE( dl.is_open() );

	REQUIRE( dl.get_symbol("rexlib_get_plugin") != nullptr );
}

TEST_CASE(
	"opening a missing dynamic library should throw",
	"[dynamic_library]"
)
{
	const auto path = get_asset_root() + get_path_separator() + "nowhere";

	CHECK_THROWS_AS( dynamic_library(path), dynamic_library_error );
	CHECK_THROWS_WITH(
		dynamic_library(path),
		Catch::Matchers::ContainsSubstring("nowhere")
	);
}

#if REXLIB_POSIX
TEST_CASE(
	"opening a dynamic library that misses a symbol should throw",
	"[dynamic_library]"
)
{
	CHECK_THROWS_AS(
		dynamic_library(get_mock_plugin_path("plugin-with-missing-symbol")),
		dynamic_library_error
	);
}
#endif
