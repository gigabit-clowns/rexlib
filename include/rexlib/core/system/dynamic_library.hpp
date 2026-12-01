// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../version.hpp"
#include "../platform/dynamic_shared_object.h"

#include <memory>
#include <string>

namespace rexlib
{

/**
 * @brief RAII style class to load, query and unload
 * dynamic libraries
 *
 */
class dynamic_library
{
public:
	/**
	 * @brief Construct an empty dynamic_library object
	 *
	 */
	REXLIB_API dynamic_library() noexcept;

	/**
	 * @brief Construct a new dynamic_library object from a file
	 *
	 * A path with a directory is resolved against the working directory;
	 * a bare file name is searched for by the system. Every symbol the
	 * library needs is resolved as it loads, so a missing one fails here
	 * rather than when it is first used.
	 *
	 * @param filename Path of the dynamic library file, in UTF-8
	 * @throws dynamic_library_error If the library cannot be loaded
	 */
	REXLIB_API explicit dynamic_library(const char* filename);

	/**
	 * @brief Construct a new dynamic_library object from a file
	 *
	 * @param filename Path of the dynamic library file, in UTF-8
	 * @throws dynamic_library_error If the library cannot be loaded
	 * @see dynamic_library(const char*)
	 */
	REXLIB_API explicit dynamic_library(const std::string& filename);

	dynamic_library(const dynamic_library& other) = delete;
	REXLIB_API dynamic_library(dynamic_library&& other) noexcept;
	REXLIB_API ~dynamic_library();

	dynamic_library& operator=(const dynamic_library& other) = delete;
	REXLIB_API dynamic_library& operator=(dynamic_library&& other) noexcept;

	REXLIB_API void swap(dynamic_library& other) noexcept;

	/**
	 * @brief Check if a dynamic library is loaded
	 *
	 * @return bool Returns true if a library is loaded
	 */
	REXLIB_API bool is_open() const noexcept;

	/**
	 * @brief Loads a dynamic library
	 *
	 * @param filename Path to the dynamic library, in UTF-8
	 * @throws dynamic_library_error If the library cannot be loaded
	 * @see dynamic_library(const char*)
	 */
	REXLIB_API void open(const char* filename);

	/**
	 * @brief Loads a dynamic library
	 *
	 * @param filename Path to the dynamic library, in UTF-8
	 * @throws dynamic_library_error If the library cannot be loaded
	 * @see dynamic_library(const char*)
	 */
	REXLIB_API void open(const std::string& filename);

	/**
	 * @brief Frees the stored dynamic library, if any
	 *
	 */
	REXLIB_API void close() noexcept;

	/**
	 * @brief Forgets the stored dynamic library, if any, without freeing it
	 *
	 * The library stays loaded until the process exits. A symbol's address,
	 * or an object its code built, stays valid however long this object
	 * lives.
	 *
	 */
	REXLIB_API void release() noexcept;

	/**
	 * @brief Get the address of a symbol
	 *
	 * @param name Name of the symbol
	 * @return void* Pointer to the symbol. nullptr if not found, or if no
	 * library is open
	 */
	REXLIB_API void* get_symbol(const char* name) const noexcept;

	/**
	 * @brief Get the address of a symbol
	 *
	 * @param name Name of the symbol
	 * @return void* Pointer to the symbol. nullptr if not found, or if no
	 * library is open
	 */
	REXLIB_API void* get_symbol(const std::string& name) const noexcept;

private:
	class implementation;

	std::unique_ptr<implementation> m_implementation;
};

/**
 * @brief Exchange two dynamic_library objects
 */
REXLIB_API void swap(dynamic_library& lhs, dynamic_library& rhs) noexcept;

} // namespace rexlib
