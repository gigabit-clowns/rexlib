// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "cuda_program_builder_registry.hpp"

#include <rexlib/core/dispatch/program_builder_registration.hpp>

/**
 * @brief Instantiate and auto-register a CUDA program builder.
 *
 * @param name Identifier of the registration object.
 * @param ... The builder type. It comes last so that the commas in its
 * template arguments do not split the macro arguments.
 */
#define REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(name, ...) \
	static const ::rexlib::program_builder_registration<__VA_ARGS__> \
	name##_program_builder_registration( \
		::rexlib::cuda::get_cuda_program_builder_registry() \
	)
