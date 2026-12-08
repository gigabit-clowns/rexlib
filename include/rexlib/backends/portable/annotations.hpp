// SPDX-License-Identifier: GPL-3.0-only

#pragma once

/**
 * @file
 * @brief The marks that portable code puts on what a backend's kernels run.
 *
 * Portable code computes on values and is compiled on the host and inside
 * the kernels of any backend whose kernels are C++. It names no backend: a
 * backend's build defines these macros for the sources it compiles for its
 * device, and every other compilation gets them empty from here.
 */

/**
 * @def REXLIB_PORTABLE_FUNCTION
 * @brief Marks a function that the host and a kernel may both call.
 *
 * Empty unless the build defines it.
 */
#ifndef REXLIB_PORTABLE_FUNCTION
	#define REXLIB_PORTABLE_FUNCTION
#endif

/**
 * @def REXLIB_KERNEL_ENTRY
 * @brief Marks a function that a backend launches as a kernel.
 *
 * Empty unless the build defines it.
 */
#ifndef REXLIB_KERNEL_ENTRY
	#define REXLIB_KERNEL_ENTRY
#endif
