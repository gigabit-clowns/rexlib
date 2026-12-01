// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/system/dynamic_library.hpp>

#include "utf8_path.hpp"

#include <rexlib/core/exceptions/dynamic_library_error.hpp>

#include <boost/dll/shared_library.hpp>

#include <atomic>
#include <utility>

namespace rexlib
{

namespace
{

/**
 * @brief The flags to load the library at a path with.
 *
 * Every symbol the library needs is resolved as it loads, and none of its
 * own is made available to others. A path with a directory is loaded from
 * there and, on Windows, the libraries it needs are looked for beside it
 * first; a bare name is searched for by the system.
 *
 * @param path The path of the library.
 * @return boost::dll::load_mode::type The flags.
 */
boost::dll::load_mode::type get_load_mode(const boost::filesystem::path& path)
{
	const auto mode =
		boost::dll::load_mode::rtld_now |
		boost::dll::load_mode::rtld_local;

	if (path.has_parent_path())
	{
		return mode | boost::dll::load_mode::load_with_altered_search_path;
	}
	return mode | boost::dll::load_mode::search_system_folders;
}

boost::dll::shared_library load(const std::string& filename)
{
	const auto path = utf8_to_path(filename);

	try
	{
		return boost::dll::shared_library(path, get_load_mode(path));
	}
	catch (const boost::dll::fs::system_error& error)
	{
		throw dynamic_library_error(filename + ": " + error.what());
	}
}

} // anonymous namespace

class dynamic_library::implementation
{
public:
	explicit implementation(const std::string& filename)
		: m_library(load(filename))
		, m_next_released(nullptr)
	{
	}

	const boost::dll::shared_library& get_library() const noexcept
	{
		return m_library;
	}

	/**
	 * @brief Keep a library loaded until the process exits.
	 *
	 * The library joins a list of the libraries kept, which is never
	 * freed.
	 *
	 * @param library The library to be kept.
	 */
	static void keep_loaded(std::unique_ptr<implementation> library) noexcept
	{
		static std::atomic<implementation*> released(nullptr);

		implementation *const kept = library.release();
		kept->m_next_released = released.load(std::memory_order_relaxed);
		while (!released.compare_exchange_weak(
			kept->m_next_released,
			kept,
			std::memory_order_release,
			std::memory_order_relaxed
		))
		{
		}
	}

private:
	boost::dll::shared_library m_library;
	implementation* m_next_released;
};

dynamic_library::dynamic_library() noexcept = default;

dynamic_library::dynamic_library(const char* filename)
	: dynamic_library(std::string(filename))
{
}

dynamic_library::dynamic_library(const std::string& filename)
	: m_implementation(std::make_unique<implementation>(filename))
{
}

dynamic_library::dynamic_library(dynamic_library&& other) noexcept = default;

dynamic_library::~dynamic_library() = default;

dynamic_library& dynamic_library::operator=(
	dynamic_library&& other
) noexcept = default;

bool dynamic_library::is_open() const noexcept
{
	return m_implementation != nullptr;
}

void dynamic_library::swap(dynamic_library& other) noexcept
{
	std::swap(m_implementation, other.m_implementation);
}

void dynamic_library::open(const char* filename)
{
	*this = dynamic_library(filename);
}

void dynamic_library::open(const std::string& filename)
{
	*this = dynamic_library(filename);
}

void dynamic_library::close() noexcept
{
	m_implementation.reset();
}

void dynamic_library::release() noexcept
{
	if (m_implementation)
	{
		implementation::keep_loaded(std::move(m_implementation));
	}
}

void* dynamic_library::get_symbol(const char* name) const noexcept
{
	if (!m_implementation)
	{
		return nullptr;
	}

	const auto& library = m_implementation->get_library();
	if (!library.has(name))
	{
		return nullptr;
	}
	return &library.get<char>(name);
}

void* dynamic_library::get_symbol(const std::string& name) const noexcept
{
	return get_symbol(name.c_str());
}

void swap(dynamic_library& lhs, dynamic_library& rhs) noexcept
{
	lhs.swap(rhs);
}

} // namespace rexlib
