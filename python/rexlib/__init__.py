# SPDX-License-Identifier: GPL-3.0-only

"""Python bindings for rexlib.

Everything below is private. `_binding` mirrors the C++ API one module
per namespace, with the same names and the same required arguments; the
modules beside it add what Python expects on top. This file is the whole
public surface.

Operations and the types they work on are here rather than in
sub-namespaces, matching both the C++ side, where they are in `rexlib`
itself, and the shape of the array libraries they are used alongside.
Device management and dispatch stay in their own modules: they are
reached for when setting up rather than when computing.
"""

from __future__ import annotations

# Imported first: on Windows it puts the library on the DLL search path,
# which importing the extension depends on.
from . import _dll_directories as _dll_directories

from ._binding import (
	dispatch as dispatch,
	hardware as hardware,
	Plugin as Plugin,
	PluginManager as PluginManager,
	ServiceCatalog as ServiceCatalog,
	Version as Version,
	get_default_plugin_directory as get_default_plugin_directory,
	get_plugin_search_path as get_plugin_search_path,
	rexlib_version as rexlib_version,
)
from ._binding.numerical import NumericalType as NumericalType
from ._binding.ops.fourier import FourierNormalization as FourierNormalization

from ._catalog import get_default_catalog as get_default_catalog
from ._context import (
	get_active_execution_context as get_active_execution_context,
)
from ._device import device as device
from ._paths import get_cmake_dir as get_cmake_dir, get_include as get_include
from ._plugins import (
	discover_entry_point_plugins as discover_entry_point_plugins,
)

from . import em as em

# Imported for its effect: it installs the Python operators onto Array,
# which has to happen before anything hands one out.
from . import _ndarray as _ndarray

from ._binding.ndarray import (
	Array as Array,
	ArrayDescriptor as ArrayDescriptor,
	is_initialized as is_initialized,
	make_contiguous_array_descriptor as make_contiguous_array_descriptor,
)
from ._ndarray import from_dlpack as from_dlpack
from ._functional import (
	abs as abs,
	add as add,
	broadcast_to as broadcast_to,
	cast as cast,
	cast_copy as cast_copy,
	copy as copy,
	divide as divide,
	empty as empty,
	expand_dims as expand_dims,
	fft as fft,
	fft2 as fft2,
	fft3 as fft3,
	fftshift as fftshift,
	fill as fill,
	flatten as flatten,
	flatten_copy as flatten_copy,
	full as full,
	ifft as ifft,
	ifft2 as ifft2,
	ifft3 as ifft3,
	ifftshift as ifftshift,
	irfft as irfft,
	irfft2 as irfft2,
	irfft3 as irfft3,
	matrix_diagonal as matrix_diagonal,
	matrix_transpose as matrix_transpose,
	modulo as modulo,
	move_axis as move_axis,
	multiply as multiply,
	negate as negate,
	ones as ones,
	permute_axes as permute_axes,
	reshape as reshape,
	reshape_copy as reshape_copy,
	rfft as rfft,
	rfft2 as rfft2,
	rfft3 as rfft3,
	squeeze as squeeze,
	subtract as subtract,
	swap_axes as swap_axes,
	to_device as to_device,
	to_device_copy as to_device_copy,
	to_host as to_host,
	to_host_copy as to_host_copy,
	transfer as transfer,
	transfer_copy as transfer_copy,
	transpose as transpose,
	zeros as zeros,
)

__all__ = [
	"Array",
	"ArrayDescriptor",
	"FourierNormalization",
	"Plugin",
	"PluginManager",
	"ServiceCatalog",
	"Version",
	"__version__",
	"abs",
	"add",
	"broadcast_to",
	"cast",
	"cast_copy",
	"copy",
	"device",
	"discover_entry_point_plugins",
	"dispatch",
	"divide",
	"em",
	"empty",
	"expand_dims",
	"fft",
	"fft2",
	"fft3",
	"fftshift",
	"fill",
	"flatten",
	"flatten_copy",
	"from_dlpack",
	"full",
	"get_active_execution_context",
	"get_cmake_dir",
	"get_default_catalog",
	"get_default_plugin_directory",
	"get_include",
	"get_plugin_search_path",
	"hardware",
	"ifft",
	"ifft2",
	"ifft3",
	"ifftshift",
	"irfft",
	"irfft2",
	"irfft3",
	"is_initialized",
	"make_contiguous_array_descriptor",
	"matrix_diagonal",
	"matrix_transpose",
	"modulo",
	"move_axis",
	"multiply",
	"negate",
	"ones",
	"permute_axes",
	"reshape",
	"reshape_copy",
	"rexlib_version",
	"rfft",
	"rfft2",
	"rfft3",
	"squeeze",
	"subtract",
	"swap_axes",
	"to_device",
	"to_device_copy",
	"to_host",
	"to_host_copy",
	"transfer",
	"transfer_copy",
	"transpose",
	"zeros",
]

__version__ = str(rexlib_version)
