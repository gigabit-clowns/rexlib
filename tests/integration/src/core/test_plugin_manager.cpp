// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/plugin_manager.hpp>

#include <rexlib/core/plugin.hpp>
#include <rexlib/core/exceptions/dynamic_library_error.hpp>
#include <rexlib/core/exceptions/plugin_load_error.hpp>
#include <rexlib/core/platform/operating_system.h>

#include <rexlib/tests/assets.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <cstdlib>
#include <stdexcept>

using namespace rexlib;

#if REXLIB_WINDOWS
	static const char PATH_SEPARATOR[] = ";";
#else
	static const char PATH_SEPARATOR[] = ":";
#endif

/**
 * @brief Sets REXLIB_PLUGINS_PATH for the duration of a test case.
 *
 * The variable is read on every call, so it has to be restored before
 * the next test case runs.
 *
 */
class scoped_plugins_path
{
public:
	scoped_plugins_path()
	{
		save();
		unset();
	}
	explicit scoped_plugins_path(const std::string &value)
	{
		save();
		set(value.c_str());
	}
	scoped_plugins_path(const scoped_plugins_path&) = delete;
	scoped_plugins_path& operator=(const scoped_plugins_path&) = delete;

	~scoped_plugins_path()
	{
		if (m_had_previous)
		{
			set(m_previous.c_str());
		}
		else
		{
			unset();
		}
	}

private:
	static constexpr const char* NAME = "REXLIB_PLUGINS_PATH";

	std::string m_previous;
	bool m_had_previous {false};

	void save()
	{
		const char* previous = std::getenv(NAME);
		if (previous)
		{
			m_previous = previous;
			m_had_previous = true;
		}
	}

	static void set(const char* value)
	{
		#if REXLIB_WINDOWS
			_putenv_s(NAME, value);
		#else
			setenv(NAME, value, 1);
		#endif
	}

	static void unset()
	{
		#if REXLIB_WINDOWS
			_putenv_s(NAME, "");
		#else
			unsetenv(NAME);
		#endif
	}
};


TEST_CASE( "load good plugin in the plugin manager", "[plugin_manager]" )
{
	plugin_manager manager;
	const auto* plugin = manager.load_plugin(
		get_mock_plugin_path("dummy-plugin")
	);
	REQUIRE( plugin->get_name() == "dummy-plugin" );
	CHECK( plugin->get_version() == version(1, 2, 3) );
	CHECK( manager.get_plugin_count() == 1 );
	CHECK( &(manager.get_plugin(0)) == plugin );
}

TEST_CASE(
	"a plugin the plugin manager loaded should stay valid after the manager "
	"is destroyed",
	"[plugin_manager]"
)
{
	const plugin* loaded = nullptr;
	{
		plugin_manager manager;
		loaded = manager.load_plugin(get_mock_plugin_path("dummy-plugin"));
	}

	CHECK( loaded->get_name() == "dummy-plugin" );
}

TEST_CASE(
	"load invalid plugin in the plugin manager should throw",
	"[plugin_manager]"
)
{
	plugin_manager manager;

	CHECK_THROWS_AS(
		manager.load_plugin("path_to_nowhere"),
		dynamic_library_error
	);
	CHECK( manager.get_plugin_count() == 0 );

	CHECK_THROWS_AS(
		manager.load_plugin(get_text_file_path()),
		dynamic_library_error
	);
	CHECK( manager.get_plugin_count() == 0 );

	CHECK_THROWS_MATCHES(
		manager.load_plugin(get_mock_plugin_path("plugin-returning-null")),
		plugin_load_error,
		Catch::Matchers::Message(
			"rexlib_get_plugin returned NULL, as REXLIB_DEFINE_PLUGIN does "
			"when the constructor of the plugin throws."
		)
	);
	CHECK( manager.get_plugin_count() == 0 );

	CHECK_THROWS_AS(
		manager.load_plugin(
			get_mock_plugin_path("plugin-throwing-on-construction")
		),
		plugin_load_error
	);
	CHECK( manager.get_plugin_count() == 0 );

	CHECK_THROWS_MATCHES(
		manager.load_plugin(
			get_mock_plugin_path("plugin-without-entry-point")
		),
		plugin_load_error,
		Catch::Matchers::Message(
			"rexlib_get_plugin symbol could not be found in shared object."
		)
	);
	CHECK( manager.get_plugin_count() == 0 );
}

TEST_CASE(
	"load a plugin that states no compatibility should throw",
	"[plugin_manager]"
)
{
	plugin_manager manager;

	CHECK_THROWS_MATCHES(
		manager.load_plugin(
			get_mock_plugin_path("plugin-without-compatibility")
		),
		plugin_load_error,
		Catch::Matchers::Message(
			"rexlib_get_plugin_compatibility symbol could not be found in "
			"shared object; a plugin defines it with REXLIB_DEFINE_PLUGIN."
		)
	);
	CHECK( manager.get_plugin_count() == 0 );
}

TEST_CASE(
	"load a plugin built against another minor version should throw",
	"[plugin_manager]"
)
{
	plugin_manager manager;

	CHECK_THROWS_AS(
		manager.load_plugin(get_mock_plugin_path("plugin-for-another-minor")),
		plugin_load_error
	);
	CHECK_THROWS_WITH(
		manager.load_plugin(get_mock_plugin_path("plugin-for-another-minor")),
		Catch::Matchers::ContainsSubstring("The plugin was built against")
	);
	CHECK( manager.get_plugin_count() == 0 );
}

TEST_CASE(
	"load a plugin built for another C++ ABI should throw",
	"[plugin_manager]"
)
{
	plugin_manager manager;

	CHECK_THROWS_AS(
		manager.load_plugin(get_mock_plugin_path("plugin-for-another-abi")),
		plugin_load_error
	);
	CHECK_THROWS_WITH(
		manager.load_plugin(get_mock_plugin_path("plugin-for-another-abi")),
		Catch::Matchers::ContainsSubstring("but rexlib was built for")
	);
	CHECK( manager.get_plugin_count() == 0 );
}

TEST_CASE(
	"load a plugin the plugin manager holds should throw",
	"[plugin_manager]"
)
{
	plugin_manager manager;
	const auto* plugin = manager.load_plugin(
		get_mock_plugin_path("dummy-plugin")
	);

	CHECK_THROWS_MATCHES(
		manager.load_plugin(get_mock_plugin_path("dummy-plugin")),
		plugin_load_error,
		Catch::Matchers::Message(
			"A plugin named \"dummy-plugin\" is already in this manager."
		)
	);
	CHECK( manager.get_plugin_count() == 1 );
	CHECK( &(manager.get_plugin(0)) == plugin );
}

TEST_CASE(
	"add a plugin the plugin manager holds should throw",
	"[plugin_manager]"
)
{
	plugin_manager manager;
	const auto* plugin = manager.load_plugin(
		get_mock_plugin_path("dummy-plugin")
	);

	CHECK_THROWS_AS( manager.add_plugin(*plugin), std::invalid_argument );
	CHECK( manager.get_plugin_count() == 1 );
}

TEST_CASE(
	"querying out out range plugin from plugin manager should throw",
	"[plugin_manager]"
)
{
	plugin_manager manager;
	manager.load_plugin(get_mock_plugin_path("dummy-plugin"));
	CHECK_THROWS_AS( manager.get_plugin(1), std::out_of_range );
	CHECK_THROWS_AS( manager.get_plugin(10), std::out_of_range );
}

TEST_CASE(
	"discover_plugins should tolerate invalid plugins",
	"[plugin_manager]"
)
{
	plugin_manager manager;
	REQUIRE_NOTHROW( discover_plugins(get_test_plugin_directory(), manager) );
	REQUIRE( manager.get_plugin_count() == 1 );

	const plugin& plugin = manager.get_plugin(0);
	CHECK( plugin.get_name() == "dummy-plugin" );
	CHECK( plugin.get_version() == version(1, 2, 3) );
}

TEST_CASE(
	"discover_plugins should find plugins in a directory whose name is not "
	"ASCII",
	"[plugin_manager]"
)
{
	plugin_manager manager;
	CHECK_NOTHROW(
		discover_plugins(get_non_ascii_test_plugin_directory(), manager)
	);
	CHECK( manager.get_plugin_count() == 1 );
	CHECK( manager.get_plugin(0).get_name() == "dummy-plugin" );
}

TEST_CASE(
	"discover_plugins should tolerate non-existing directories",
	"[plugin_manager]"
)
{
	plugin_manager manager;
	CHECK_NOTHROW(
		discover_plugins("/path/to/nowhere/dshfjbfnmxbcusdfj", manager)
	);
	CHECK( manager.get_plugin_count() == 0 );
}

TEST_CASE(
	"get_plugin_search_path should end with the default directory",
	"[plugin_manager]"
)
{
	const scoped_plugins_path guard;

	const auto path = get_plugin_search_path();
	REQUIRE( path.size() == 1 );
	CHECK( path.back() == get_default_plugin_directory() );
}

TEST_CASE(
	"get_plugin_search_path should prepend the environment entries",
	"[plugin_manager]"
)
{
	const scoped_plugins_path guard(
		std::string("/first") + PATH_SEPARATOR + "/second"
	);

	const auto path = get_plugin_search_path();
	REQUIRE( path.size() == 3 );
	REQUIRE( path[0] == "/first" );
	REQUIRE( path[1] == "/second" );
	CHECK( path[2] == get_default_plugin_directory() );
}

TEST_CASE(
	"get_plugin_search_path should drop empty entries",
	"[plugin_manager]"
)
{
	const scoped_plugins_path guard(
		std::string(PATH_SEPARATOR) + PATH_SEPARATOR + "/only" +
		PATH_SEPARATOR + PATH_SEPARATOR
	);

	const auto path = get_plugin_search_path();
	REQUIRE( path.size() == 2 );
	REQUIRE( path[0] == "/only" );
	CHECK( path[1] == get_default_plugin_directory() );
}

TEST_CASE(
	"get_plugin_search_path should remove duplicates",
	"[plugin_manager]"
)
{
	const scoped_plugins_path guard(
		std::string("/twice") + PATH_SEPARATOR + "/twice" +
		PATH_SEPARATOR + get_default_plugin_directory()
	);

	const auto path = get_plugin_search_path();
	REQUIRE( path.size() == 2 );
	REQUIRE( path[0] == "/twice" );
	CHECK( path[1] == get_default_plugin_directory() );
}

TEST_CASE(
	"discover_plugins should search every entry of the path",
	"[plugin_manager]"
)
{
	const scoped_plugins_path guard(get_test_plugin_directory());

	plugin_manager manager;
	CHECK_NOTHROW( discover_plugins(manager) );
	CHECK( manager.get_plugin_count() == 1 );
	CHECK( manager.get_plugin(0).get_name() == "dummy-plugin" );
}
