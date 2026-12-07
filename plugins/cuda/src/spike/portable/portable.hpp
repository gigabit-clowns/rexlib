// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// A0 spike. The two generic macros of portable element code. A backend's
// build supplies their expansion in one of three ways, compared by E1:
// (a) definitions on the command line, (b) a forced include, (c) a
// configuration header that REXLIB_PORTABLE_CONFIGURATION names.
#ifdef REXLIB_PORTABLE_CONFIGURATION
#include REXLIB_PORTABLE_CONFIGURATION
#endif

#ifndef REXLIB_PORTABLE_FUNCTION
#define REXLIB_PORTABLE_FUNCTION
#endif

#ifndef REXLIB_KERNEL_ENTRY
#define REXLIB_KERNEL_ENTRY
#endif
