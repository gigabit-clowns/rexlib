# SPDX-License-Identifier: GPL-3.0-only

"""Array operations with an optional, implicit execution context.

Wraps `rexlib._binding.functional`: same functions and parameter
order, but `context` defaults to the active one (see
`rexlib.get_active_execution_context`) instead of being required. The
creation functions also take a shape and data type in place of a
descriptor, and allocate on the device unless told otherwise.
"""

from __future__ import annotations
import types
from collections.abc import Sequence
from typing import Any

from ._binding import functional as _raw
from ._binding.layout import Slice
from ._binding.ndarray import (
	Array,
	ArrayDescriptor,
	make_contiguous_array_descriptor,
)
from ._binding.numerical import NumericalType
from ._binding.hardware import MemoryResourceAffinity
from ._binding.dispatch import ExecutionContext
from ._binding.ops.fourier import FourierNormalization
from ._context import get_active_execution_context

def _resolve_context(context: ExecutionContext | None) -> ExecutionContext:
	if context is None:
		context = get_active_execution_context()
		if context.device_context.device_session is None:
			raise RuntimeError(
				"No execution context was provided and there is no active "
				"device context. Pass context= explicitly or use "
				"'with rexlib.device(...):'."
			)
	return context

# -- arithmetic -----------------------------------------------------------

def add(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise sum of two arrays."""
	return _raw.add(x, y, _resolve_context(context), out)

def subtract(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise difference of two arrays."""
	return _raw.subtract(x, y, _resolve_context(context), out)

def negate(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise negation of an array."""
	return _raw.negate(x, _resolve_context(context), out)

def abs(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise absolute value of an array."""
	return _raw.abs(x, _resolve_context(context), out)

def multiply(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise product of two arrays.

	Both have one data type, or one is complex and the other real of the same
	precision. The product is then complex: each part of a complex element
	times the real one.

	Args:
		x: The first factor.
		y: The second factor.
		context: The execution context. Defaults to the active one.
		out: An array to write the product into.

	Returns:
		The product.
	"""
	return _raw.multiply(x, y, _resolve_context(context), out)

def divide(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise quotient of two arrays.

	Both have one data type, or the dividend is complex and the divisor real
	of the same precision. The quotient is then complex: each part of a
	complex element divided by the real one.

	Args:
		x: The dividend.
		y: The divisor.
		context: The execution context. Defaults to the active one.
		out: An array to write the quotient into.

	Returns:
		The quotient.
	"""
	return _raw.divide(x, y, _resolve_context(context), out)

def modulo(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise remainder of dividing two arrays."""
	return _raw.modulo(x, y, _resolve_context(context), out)

def floor_divide(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise quotient of two arrays, rounded down."""
	return _raw.floor_divide(x, y, _resolve_context(context), out)

def sign(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise sign of an array."""
	return _raw.sign(x, _resolve_context(context), out)

def divmod(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	quotient: Array | None = None,
	remainder: Array | None = None
) -> tuple[Array, Array]:
	"""Compute the element-wise floored quotient and remainder at once.

	Args:
		x: The dividend.
		y: The divisor.
		context: The execution context. Defaults to the active one.
		quotient: An array to write the quotient into.
		remainder: An array to write the remainder into.

	Returns:
		The quotient and the remainder, as `floor_divide` and `modulo`
		give them.
	"""
	return _raw.divmod(
		x, y, _resolve_context(context), quotient, remainder
	)

# -- cast -------------------------------------------------------------------

def cast(
	input: Array, target_type: NumericalType,
	context: ExecutionContext | None = None
) -> Array:
	"""Cast an array to a different numerical type in place."""
	return _raw.cast(input, target_type, _resolve_context(context))

def cast_copy(
	input: Array, target_type: NumericalType,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Cast an array to a different numerical type, returning a copy."""
	return _raw.cast_copy(input, target_type, _resolve_context(context), out)

# -- transfer -----------------------------------------------------------

def transfer(
	input: Array, affinity: MemoryResourceAffinity,
	context: ExecutionContext | None = None
) -> Array:
	"""Move an array to a different memory resource affinity in place."""
	return _raw.transfer(input, affinity, _resolve_context(context))

def transfer_copy(
	input: Array, affinity: MemoryResourceAffinity,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Move an array to a different memory resource affinity as a copy."""
	return _raw.transfer_copy(input, affinity, _resolve_context(context), out)

def to_device(
	input: Array,
	context: ExecutionContext | None = None
) -> Array:
	"""Move an array to the device's memory resource affinity in place."""
	return _raw.to_device(input, _resolve_context(context))

def to_device_copy(
	input: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Move an array to the device's memory resource affinity as a copy."""
	return _raw.to_device_copy(input, _resolve_context(context), out)

def to_host(
	input: Array,
	context: ExecutionContext | None = None
) -> Array:
	"""Move an array to the host's memory resource affinity in place."""
	return _raw.to_host(input, _resolve_context(context))

def to_host_copy(
	input: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Move an array to the host's memory resource affinity as a copy."""
	return _raw.to_host_copy(input, _resolve_context(context), out)

# -- creation -----------------------------------------------------------

def _resolve_descriptor(
	shape: ArrayDescriptor | int | Sequence[int],
	data_type: NumericalType | None
) -> ArrayDescriptor:
	if isinstance(shape, ArrayDescriptor):
		if data_type is not None:
			raise TypeError(
				"data_type cannot be given with an ArrayDescriptor, which "
				"carries its own"
			)
		return shape
	if data_type is None:
		raise TypeError("data_type is required when a shape is given")
	if not isinstance(data_type, NumericalType):
		raise TypeError(
			"data_type must be a NumericalType, not "
			f"'{type(data_type).__name__}'"
		)
	extents = [shape] if isinstance(shape, int) else list(shape)
	return make_contiguous_array_descriptor(extents, data_type)

def empty(
	shape: ArrayDescriptor | int | Sequence[int],
	data_type: NumericalType | None = None,
	*,
	affinity: MemoryResourceAffinity = MemoryResourceAffinity.device,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Create an array with uninitialized contents.

	Args:
		shape: The extents of a contiguous array, as an int or a sequence
			of ints, or the descriptor of the array.
		data_type: Element type of the array. Required with a shape, and
			not accepted with a descriptor.
		affinity: Affinity of the memory resource the array is allocated
			in. Defaults to the device's, which is host memory when the
			device is the CPU.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The array.
	"""
	return _raw.empty(
		_resolve_descriptor(shape, data_type), affinity,
		_resolve_context(context), out
	)

def zeros(
	shape: ArrayDescriptor | int | Sequence[int],
	data_type: NumericalType | None = None,
	*,
	affinity: MemoryResourceAffinity = MemoryResourceAffinity.device,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Create an array filled with zeros.

	Args:
		shape: The extents of a contiguous array, as an int or a sequence
			of ints, or the descriptor of the array.
		data_type: Element type of the array. Required with a shape, and
			not accepted with a descriptor.
		affinity: Affinity of the memory resource the array is allocated
			in. Defaults to the device's, which is host memory when the
			device is the CPU.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The array.
	"""
	return _raw.zeros(
		_resolve_descriptor(shape, data_type), affinity,
		_resolve_context(context), out
	)

def ones(
	shape: ArrayDescriptor | int | Sequence[int],
	data_type: NumericalType | None = None,
	*,
	affinity: MemoryResourceAffinity = MemoryResourceAffinity.device,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Create an array filled with ones.

	Args:
		shape: The extents of a contiguous array, as an int or a sequence
			of ints, or the descriptor of the array.
		data_type: Element type of the array. Required with a shape, and
			not accepted with a descriptor.
		affinity: Affinity of the memory resource the array is allocated
			in. Defaults to the device's, which is host memory when the
			device is the CPU.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The array.
	"""
	return _raw.ones(
		_resolve_descriptor(shape, data_type), affinity,
		_resolve_context(context), out
	)

def full(
	shape: ArrayDescriptor | int | Sequence[int],
	fill_value: Any,
	data_type: NumericalType | None = None,
	*,
	affinity: MemoryResourceAffinity = MemoryResourceAffinity.device,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Create an array filled with the given value.

	Args:
		shape: The extents of a contiguous array, as an int or a sequence
			of ints, or the descriptor of the array.
		fill_value: Value of every element, converted to the element type.
		data_type: Element type of the array. Required with a shape, and
			not accepted with a descriptor.
		affinity: Affinity of the memory resource the array is allocated
			in. Defaults to the device's, which is host memory when the
			device is the CPU.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The array.
	"""
	return _raw.full(
		_resolve_descriptor(shape, data_type), affinity, fill_value,
		_resolve_context(context), out
	)

def arange(
	start: Any,
	stop: Any = None,
	step: Any = None,
	*,
	data_type: NumericalType,
	affinity: MemoryResourceAffinity = MemoryResourceAffinity.device,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Create a one dimensional array holding an arithmetic progression.

	Called with one bound, as `arange(stop, ...)`, it counts from zero, as
	Python's `range` does.

	Args:
		start: Value of the first element, or the stop when it is the
			only bound given.
		stop: Value the progression stops before.
		step: Difference between one element and the next. Defaults to
			one.
		data_type: Element type of the array, which the bounds are
			converted to.
		affinity: Affinity of the memory resource the array is allocated
			in. Defaults to the device's, which is host memory when the
			device is the CPU.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The progression, stopping before `stop` is reached or passed.
	"""
	context = _resolve_context(context)
	if stop is None:
		if step is None:
			return _raw.arange(start, data_type, affinity, context, out)
		start, stop = 0, start
	if step is None:
		return _raw.arange(start, stop, data_type, affinity, context, out)
	return _raw.arange(
		start, stop, step, data_type, affinity, context, out
	)

def linspace(  # noqa: PLR0913
	start: Any,
	stop: Any,
	count: int,
	endpoint: bool = True,
	*,
	data_type: NumericalType,
	affinity: MemoryResourceAffinity = MemoryResourceAffinity.device,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Create a one dimensional array of evenly spaced samples.

	Args:
		start: Value of the first element.
		stop: End of the sampled segment.
		count: Number of samples.
		endpoint: Whether `stop` is itself a sample.
		data_type: Element type of the array, a floating point or complex
			type, which the bounds are converted to.
		affinity: Affinity of the memory resource the array is allocated
			in. Defaults to the device's, which is host memory when the
			device is the CPU.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The samples.
	"""
	return _raw.linspace(
		start, stop, count, endpoint, data_type, affinity,
		_resolve_context(context), out
	)

def copy(
	source: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Create a copy of an array."""
	return _raw.copy(source, _resolve_context(context), out)

def fill(
	out: Array, fill_value: Any,
	context: ExecutionContext | None = None
) -> None:
	"""Fill an array with the given value in place."""
	_raw.fill(out, fill_value, _resolve_context(context))

# -- fourier --------------------------------------------------------------

def _resolve_normalization(
	norm: str | FourierNormalization
) -> FourierNormalization:
	if isinstance(norm, FourierNormalization):
		return norm
	return FourierNormalization[norm]

def fft(
	x: Array,
	axes: Sequence[int] | None = None,
	norm: str | FourierNormalization = "backward",
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Transform an array to the frequency domain.

	Args:
		x: The array.
		axes: The axes to transform. Negative values count from the end.
			Defaults to the last axis.
		norm: Which of a transform and its inverse divides by the number
			of samples: "backward", "ortho" or "forward", as in NumPy.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The transformed array.
	"""
	if axes is None:
		return _raw.fft(
			x, _resolve_normalization(norm),
			_resolve_context(context), out
		)
	return _raw.fft(
		x, list(axes), _resolve_normalization(norm),
		_resolve_context(context), out
	)

def fft2(
	x: Array,
	norm: str | FourierNormalization = "backward",
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Transform the last two axes to the frequency domain.

	Args:
		x: The array.
		norm: Which of a transform and its inverse divides by the number
			of samples: "backward", "ortho" or "forward", as in NumPy.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The transformed array.
	"""
	return _raw.fft2(
		x, _resolve_normalization(norm),
		_resolve_context(context), out
	)

def fft3(
	x: Array,
	norm: str | FourierNormalization = "backward",
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Transform the last three axes to the frequency domain.

	Args:
		x: The array.
		norm: Which of a transform and its inverse divides by the number
			of samples: "backward", "ortho" or "forward", as in NumPy.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The transformed array.
	"""
	return _raw.fft3(
		x, _resolve_normalization(norm),
		_resolve_context(context), out
	)

def ifft(
	x: Array,
	axes: Sequence[int] | None = None,
	norm: str | FourierNormalization = "backward",
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Transform a spectrum back to the signal domain.

	Args:
		x: The array.
		axes: The axes to transform. Negative values count from the end.
			Defaults to the last axis.
		norm: Which of a transform and its inverse divides by the number
			of samples: "backward", "ortho" or "forward", as in NumPy.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The transformed array.
	"""
	if axes is None:
		return _raw.ifft(
			x, _resolve_normalization(norm),
			_resolve_context(context), out
		)
	return _raw.ifft(
		x, list(axes), _resolve_normalization(norm),
		_resolve_context(context), out
	)

def ifft2(
	x: Array,
	norm: str | FourierNormalization = "backward",
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Transform the last two axes back to the signal domain.

	Args:
		x: The array.
		norm: Which of a transform and its inverse divides by the number
			of samples: "backward", "ortho" or "forward", as in NumPy.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The transformed array.
	"""
	return _raw.ifft2(
		x, _resolve_normalization(norm),
		_resolve_context(context), out
	)

def ifft3(
	x: Array,
	norm: str | FourierNormalization = "backward",
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Transform the last three axes back to the signal domain.

	Args:
		x: The array.
		norm: Which of a transform and its inverse divides by the number
			of samples: "backward", "ortho" or "forward", as in NumPy.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The transformed array.
	"""
	return _raw.ifft3(
		x, _resolve_normalization(norm),
		_resolve_context(context), out
	)

def rfft(
	x: Array,
	axes: Sequence[int] | None = None,
	norm: str | FourierNormalization = "backward",
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Transform a real array to its half spectrum.

	Args:
		x: The array.
		axes: The axes to transform. Negative values count from the end.
			Defaults to the last axis.
		norm: Which of a transform and its inverse divides by the number
			of samples: "backward", "ortho" or "forward", as in NumPy.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The transformed array.
	"""
	if axes is None:
		return _raw.rfft(
			x, _resolve_normalization(norm),
			_resolve_context(context), out
		)
	return _raw.rfft(
		x, list(axes), _resolve_normalization(norm),
		_resolve_context(context), out
	)

def rfft2(
	x: Array,
	norm: str | FourierNormalization = "backward",
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Transform the last two axes of a real array to a half spectrum.

	Args:
		x: The array.
		norm: Which of a transform and its inverse divides by the number
			of samples: "backward", "ortho" or "forward", as in NumPy.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The transformed array.
	"""
	return _raw.rfft2(
		x, _resolve_normalization(norm),
		_resolve_context(context), out
	)

def rfft3(
	x: Array,
	norm: str | FourierNormalization = "backward",
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Transform the last three axes of a real array to a half spectrum.

	Args:
		x: The array.
		norm: Which of a transform and its inverse divides by the number
			of samples: "backward", "ortho" or "forward", as in NumPy.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The transformed array.
	"""
	return _raw.rfft3(
		x, _resolve_normalization(norm),
		_resolve_context(context), out
	)

def irfft(
	x: Array,
	extent: int,
	axes: Sequence[int] | None = None,
	norm: str | FourierNormalization = "backward",
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Transform a half spectrum back to a real array.

	The half spectrum is that of a real signal. Any other gives a result
	that depends on the backend.

	Args:
		x: The array.
		extent: The number of samples along the last axis
			transformed, which its half spectrum does not tell.
		axes: The axes to transform. Negative values count from the end.
			Defaults to the last axis.
		norm: Which of a transform and its inverse divides by the number
			of samples: "backward", "ortho" or "forward", as in NumPy.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The transformed array.
	"""
	if axes is None:
		return _raw.irfft(
			x, extent, _resolve_normalization(norm),
			_resolve_context(context), out
		)
	return _raw.irfft(
		x, list(axes), extent, _resolve_normalization(norm),
		_resolve_context(context), out
	)

def irfft2(
	x: Array,
	extent: int,
	norm: str | FourierNormalization = "backward",
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Transform a half spectrum of the last two axes back to a real array.

	Args:
		x: The array.
		extent: The number of samples along the last axis, which its
			half spectrum does not tell.
		norm: Which of a transform and its inverse divides by the number
			of samples: "backward", "ortho" or "forward", as in NumPy.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The transformed array.
	"""
	return _raw.irfft2(
		x, extent, _resolve_normalization(norm),
		_resolve_context(context), out
	)

def irfft3(
	x: Array,
	extent: int,
	norm: str | FourierNormalization = "backward",
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Transform a half spectrum of the last three axes back to a real array.

	Args:
		x: The array.
		extent: The number of samples along the last axis, which its
			half spectrum does not tell.
		norm: Which of a transform and its inverse divides by the number
			of samples: "backward", "ortho" or "forward", as in NumPy.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The transformed array.
	"""
	return _raw.irfft3(
		x, extent, _resolve_normalization(norm),
		_resolve_context(context), out
	)

def fftshift(
	x: Array,
	axes: Sequence[int] | None = None,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Move the zero frequency of a spectrum to its centre.

	Args:
		x: The array.
		axes: The axes to shift. Negative values count from the end.
			Defaults to every axis.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The shifted array.
	"""
	if axes is None:
		return _raw.fftshift(x, _resolve_context(context), out)
	return _raw.fftshift(x, list(axes), _resolve_context(context), out)

def ifftshift(
	x: Array,
	axes: Sequence[int] | None = None,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Undo fftshift, moving the centre back to index 0.

	Args:
		x: The array.
		axes: The axes to shift. Negative values count from the end.
			Defaults to every axis.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The shifted array.
	"""
	if axes is None:
		return _raw.ifftshift(x, _resolve_context(context), out)
	return _raw.ifftshift(x, list(axes), _resolve_context(context), out)

# -- bitwise ------------------------------------------------------------

def bitwise_and(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise bitwise AND of two arrays."""
	return _raw.bitwise_and(x, y, _resolve_context(context), out)

def bitwise_or(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise bitwise OR of two arrays."""
	return _raw.bitwise_or(x, y, _resolve_context(context), out)

def bitwise_xor(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise bitwise XOR of two arrays."""
	return _raw.bitwise_xor(x, y, _resolve_context(context), out)

def bitwise_not(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise bitwise complement of an array."""
	return _raw.bitwise_not(x, _resolve_context(context), out)

def left_shift(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Shift the bits of x left by y, element-wise."""
	return _raw.left_shift(x, y, _resolve_context(context), out)

def right_shift(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Shift the bits of x right by y, element-wise."""
	return _raw.right_shift(x, y, _resolve_context(context), out)

# -- compare ------------------------------------------------------------

def equal(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Test element-wise whether two arrays are equal."""
	return _raw.equal(x, y, _resolve_context(context), out)

def not_equal(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Test element-wise whether two arrays differ."""
	return _raw.not_equal(x, y, _resolve_context(context), out)

def less(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Test element-wise whether x is less than y."""
	return _raw.less(x, y, _resolve_context(context), out)

def less_equal(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Test element-wise whether x is at most y."""
	return _raw.less_equal(x, y, _resolve_context(context), out)

def greater(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Test element-wise whether x is greater than y."""
	return _raw.greater(x, y, _resolve_context(context), out)

def greater_equal(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Test element-wise whether x is at least y."""
	return _raw.greater_equal(x, y, _resolve_context(context), out)

# -- complex ------------------------------------------------------------

def real(x: Array) -> Array:
	"""View the real part of an array.

	Nothing is computed: the result aliases `x`, and writing through it
	writes into `x`. A real array is its own real part.

	Args:
		x: The array.

	Returns:
		A view of the real part of `x`.
	"""
	return _raw.real(x)

def imag(x: Array) -> Array:
	"""View the imaginary part of a complex array.

	Nothing is computed: the result aliases `x`, and writing through it
	writes into `x`.

	Args:
		x: The array, which must be complex.

	Returns:
		A view of the imaginary part of `x`.

	Raises:
		ValueError: `x` is not complex.
	"""
	return _raw.imag(x)

def conjugate(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise complex conjugate of an array."""
	return _raw.conjugate(x, _resolve_context(context), out)

def angle(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise argument of a complex array."""
	return _raw.angle(x, _resolve_context(context), out)

# -- floating point -----------------------------------------------------

def sign_bit(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Test element-wise whether the sign bit of an array is set."""
	return _raw.sign_bit(x, _resolve_context(context), out)

def copysign(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Give x the sign of y, element-wise."""
	return _raw.copysign(x, y, _resolve_context(context), out)

# -- indexing -----------------------------------------------------------

def take_along_axis(
	x: Array, indices: Array,
	axis: int,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Take the elements of an array at the indices along an axis.

	Along the axis the result has the extent of indices, and x holds n
	elements, at least one. The other axes of x and indices broadcast.

	An index below zero counts from the end, as index + n. An index that
	is still outside [0, n) takes the nearest end.

	Args:
		x: The array to take the elements of.
		indices: The positions along the axis, an int64 array.
		axis: The axis to take along. Negative values count from the end.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The elements taken, with the type of x.
	"""
	return _raw.take_along_axis(
		x, indices, axis, _resolve_context(context), out
	)

def add_along_axis(
	x: Array, indices: Array, values: Array,
	axis: int,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Add values to the elements of an array at the indices along an axis.

	Along the axis x and the result hold n elements, at least one, and
	indices and values share an extent of their own. The other axes of the
	three broadcast.

	An index below zero counts from the end, as index + n. An index that
	is still outside [0, n) takes the nearest end. Values that share an
	index are added one after another, in the order they have along the
	axis.

	Args:
		x: The array to add into.
		indices: The positions along the axis, an int64 array.
		values: The values to add, with the type of x.
		axis: The axis to add along. Negative values count from the end.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into. Pass x to update it in
			place.

	Returns:
		The sums, with the type of x.
	"""
	return _raw.add_along_axis(
		x, indices, values, axis, _resolve_context(context), out
	)

# -- linalg -------------------------------------------------------------

def matmul(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Multiply two arrays as stacks of matrices."""
	return _raw.matmul(x, y, _resolve_context(context), out)

def matvec(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Multiply a stack of matrices by a stack of vectors."""
	return _raw.matvec(x, y, _resolve_context(context), out)

def vecmat(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Multiply a stack of vectors by a stack of matrices."""
	return _raw.vecmat(x, y, _resolve_context(context), out)

def vecdot(
	x: Array, y: Array,
	axis: int | None = None,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Contract two arrays along one axis, broadcasting the rest.

	Args:
		x: The first array.
		y: The second array.
		axis: The axis to contract along. Negative values count from the
			end. Defaults to the last axis.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The contracted products, without the contracted axis.
	"""
	if axis is None:
		return _raw.vecdot(x, y, _resolve_context(context), out)
	return _raw.vecdot(x, y, axis, _resolve_context(context), out)

def cross(
	x: Array, y: Array,
	axis: int | None = None,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Take the cross product of two arrays along one axis.

	Args:
		x: The first array.
		y: The second array.
		axis: The axis to take the product along, of three components.
			Negative values count from the end. Defaults to the last axis.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The cross products.
	"""
	if axis is None:
		return _raw.cross(x, y, _resolve_context(context), out)
	return _raw.cross(x, y, axis, _resolve_context(context), out)

# -- logical ------------------------------------------------------------

def logical_and(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise logical AND of two arrays."""
	return _raw.logical_and(x, y, _resolve_context(context), out)

def logical_or(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise logical OR of two arrays."""
	return _raw.logical_or(x, y, _resolve_context(context), out)

def logical_xor(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise logical XOR of two arrays."""
	return _raw.logical_xor(x, y, _resolve_context(context), out)

def logical_not(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise logical negation of an array."""
	return _raw.logical_not(x, _resolve_context(context), out)

def is_nan(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Test element-wise whether an array holds NaN."""
	return _raw.is_nan(x, _resolve_context(context), out)

def is_inf(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Test element-wise whether an array holds an infinity."""
	return _raw.is_inf(x, _resolve_context(context), out)

def is_finite(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Test element-wise whether an array holds a finite value."""
	return _raw.is_finite(x, _resolve_context(context), out)

# -- power --------------------------------------------------------------

def power(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Raise x to the power y, element-wise."""
	return _raw.power(x, y, _resolve_context(context), out)

def square(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise square of an array."""
	return _raw.square(x, _resolve_context(context), out)

def abs2(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise squared modulus of an array.

	The result is real: that of a complex array has the real type of its
	precision, and that of any other the type of x.
	"""
	return _raw.abs2(x, _resolve_context(context), out)

def reciprocal(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise reciprocal of an array."""
	return _raw.reciprocal(x, _resolve_context(context), out)

def sqrt(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise square root of an array."""
	return _raw.sqrt(x, _resolve_context(context), out)

def cbrt(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise cube root of an array."""
	return _raw.cbrt(x, _resolve_context(context), out)

def exp(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise exponential of an array."""
	return _raw.exp(x, _resolve_context(context), out)

def exp2(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute 2 raised to each element of an array."""
	return _raw.exp2(x, _resolve_context(context), out)

def expm1(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute exp(x) - 1 element-wise, exact for small x."""
	return _raw.expm1(x, _resolve_context(context), out)

def log(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise natural logarithm of an array."""
	return _raw.log(x, _resolve_context(context), out)

def log2(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise base 2 logarithm of an array."""
	return _raw.log2(x, _resolve_context(context), out)

def log10(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise base 10 logarithm of an array."""
	return _raw.log10(x, _resolve_context(context), out)

def log1p(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute log(1 + x) element-wise, exact for small x."""
	return _raw.log1p(x, _resolve_context(context), out)

def softmax(
	x: Array,
	axes: Sequence[int] | None = None,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Divide the exponentials by their sum along the given axes.

	The exponentials are taken relative to the largest element along the
	axes, so they do not overflow, and the results along the axes add up
	to one. Where the elements along the axes hold +inf or a NaN, or are
	all -inf, every result along them is NaN.

	Args:
		x: The array of scores, of a floating point type.
		axes: The axes the sum is taken over. Negative values count from
			the end. Defaults to every axis.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into. It may be x.

	Returns:
		The quotients.
	"""
	if axes is None:
		return _raw.softmax(x, _resolve_context(context), out)
	return _raw.softmax(x, list(axes), _resolve_context(context), out)

# -- random -------------------------------------------------------------

def make_key(
	seed: int,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Create a key from a seed.

	Args:
		seed: The seed, an unsigned 64-bit integer, which the key holds
			unchanged.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		A uint64 array without axes, in device memory, holding the key.
	"""
	return _raw.make_key(seed, _resolve_context(context), out)

def entropy_seed() -> int:
	"""Draw a seed from the entropy source of the system.

	Returns:
		A different 64-bit seed on every call.
	"""
	return _raw.entropy_seed()

def fold_in_key(
	key: Array, data: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Derive keys from keys and values.

	Args:
		key: The uint64 keys.
		data: The uint64 values folded into the keys. It broadcasts
			against `key`.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The derived keys.
	"""
	return _raw.fold_in_key(key, data, _resolve_context(context), out)

def split_key(
	key: Array, count: int,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Derive a sequence of keys from every key.

	Args:
		key: The uint64 keys.
		count: The number of keys derived from every key.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The derived keys: the shape of `key` followed by one axis of
		`count` elements.
	"""
	return _raw.split_key(key, count, _resolve_context(context), out)

# -- reduction ----------------------------------------------------------

def _reduce(
	reduction,
	x: Array,
	axes: Sequence[int] | None,
	keep_dimensions: bool,
	context: ExecutionContext | None,
	out: Array | None
) -> Array:
	context = _resolve_context(context)
	if axes is None:
		if not keep_dimensions:
			return reduction(x, context, out)
		axes = range(len(x.shape))
	return reduction(x, list(axes), keep_dimensions, context, out)

def sum(
	x: Array,
	axes: Sequence[int] | None = None,
	keep_dimensions: bool = False,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Sum the elements of an array along the given axes.

	Args:
		x: The array.
		axes: The axes to reduce over. Negative values count from the end.
			Defaults to every axis; an empty sequence reduces over none.
		keep_dimensions: Whether the reduced axes are kept with an extent
			of one instead of being dropped.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The sums.
	"""
	return _reduce(_raw.sum, x, axes, keep_dimensions, context, out)

def product(
	x: Array,
	axes: Sequence[int] | None = None,
	keep_dimensions: bool = False,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Multiply the elements of an array along the given axes.

	Args:
		x: The array.
		axes: The axes to reduce over. Negative values count from the end.
			Defaults to every axis; an empty sequence reduces over none.
		keep_dimensions: Whether the reduced axes are kept with an extent
			of one instead of being dropped.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The products.
	"""
	return _reduce(_raw.product, x, axes, keep_dimensions, context, out)

def amin(
	x: Array,
	axes: Sequence[int] | None = None,
	keep_dimensions: bool = False,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Find the smallest element of an array along the given axes.

	Args:
		x: The array.
		axes: The axes to reduce over. Negative values count from the end.
			Defaults to every axis; an empty sequence reduces over none.
		keep_dimensions: Whether the reduced axes are kept with an extent
			of one instead of being dropped.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The smallest elements.
	"""
	return _reduce(_raw.amin, x, axes, keep_dimensions, context, out)

def amax(
	x: Array,
	axes: Sequence[int] | None = None,
	keep_dimensions: bool = False,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Find the largest element of an array along the given axes.

	Args:
		x: The array.
		axes: The axes to reduce over. Negative values count from the end.
			Defaults to every axis; an empty sequence reduces over none.
		keep_dimensions: Whether the reduced axes are kept with an extent
			of one instead of being dropped.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The largest elements.
	"""
	return _reduce(_raw.amax, x, axes, keep_dimensions, context, out)

def all(
	x: Array,
	axes: Sequence[int] | None = None,
	keep_dimensions: bool = False,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Test whether every element along the given axes is true.

	Args:
		x: The array.
		axes: The axes to reduce over. Negative values count from the end.
			Defaults to every axis; an empty sequence reduces over none.
		keep_dimensions: Whether the reduced axes are kept with an extent
			of one instead of being dropped.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		Whether every element is true, as booleans.
	"""
	return _reduce(_raw.all, x, axes, keep_dimensions, context, out)

def any(
	x: Array,
	axes: Sequence[int] | None = None,
	keep_dimensions: bool = False,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Test whether any element along the given axes is true.

	Args:
		x: The array.
		axes: The axes to reduce over. Negative values count from the end.
			Defaults to every axis; an empty sequence reduces over none.
		keep_dimensions: Whether the reduced axes are kept with an extent
			of one instead of being dropped.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		Whether any element is true, as booleans.
	"""
	return _reduce(_raw.any, x, axes, keep_dimensions, context, out)

def argmin(
	x: Array,
	axes: Sequence[int] | None = None,
	keep_dimensions: bool = False,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Find the index of the smallest element along the given axes.

	Args:
		x: The array.
		axes: The axes to reduce over. Negative values count from the end.
			Defaults to every axis; an empty sequence reduces over none.
		keep_dimensions: Whether the reduced axes are kept with an extent
			of one instead of being dropped.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The indices of the first smallest elements.
	"""
	return _reduce(_raw.argmin, x, axes, keep_dimensions, context, out)

def argmax(
	x: Array,
	axes: Sequence[int] | None = None,
	keep_dimensions: bool = False,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Find the index of the largest element along the given axes.

	Args:
		x: The array.
		axes: The axes to reduce over. Negative values count from the end.
			Defaults to every axis; an empty sequence reduces over none.
		keep_dimensions: Whether the reduced axes are kept with an extent
			of one instead of being dropped.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The indices of the first largest elements.
	"""
	return _reduce(_raw.argmax, x, axes, keep_dimensions, context, out)

def count_nonzero(
	x: Array,
	axes: Sequence[int] | None = None,
	keep_dimensions: bool = False,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Count the elements that are not zero along the given axes.

	Args:
		x: The array.
		axes: The axes to reduce over. Negative values count from the end.
			Defaults to every axis; an empty sequence reduces over none.
		keep_dimensions: Whether the reduced axes are kept with an extent
			of one instead of being dropped.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The counts.
	"""
	return _reduce(_raw.count_nonzero, x, axes, keep_dimensions, context, out)

def mean(
	x: Array,
	axes: Sequence[int] | None = None,
	keep_dimensions: bool = False,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Average the elements of an array along the given axes.

	Args:
		x: The array.
		axes: The axes to reduce over. Negative values count from the end.
			Defaults to every axis; an empty sequence reduces over none.
		keep_dimensions: Whether the reduced axes are kept with an extent
			of one instead of being dropped.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The means.
	"""
	return _reduce(_raw.mean, x, axes, keep_dimensions, context, out)

def logsumexp(
	x: Array,
	axes: Sequence[int] | None = None,
	keep_dimensions: bool = False,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Take the logarithm of the sum of the exponentials along the given axes.

	The result is finite whenever the elements are: the exponentials are
	taken relative to the largest element, so they do not overflow. An
	element that is -inf adds nothing, and a reduction over no element
	gives -inf.

	Args:
		x: The array, of a floating point type.
		axes: The axes to reduce over. Negative values count from the end.
			Defaults to every axis; an empty sequence reduces over none.
		keep_dimensions: Whether the reduced axes are kept with an extent
			of one instead of being dropped.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The logarithms of the sums.
	"""
	return _reduce(_raw.logsumexp, x, axes, keep_dimensions, context, out)

def cumulative_sum(
	x: Array,
	axis: int,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Add the elements along an axis, keeping every partial sum.

	Element i of the result along the axis is the sum of the elements 0
	to i of x along it. A backend adds them in an order of its own, at
	least in the precision of the element type of x, so integers wrap,
	and gives the same result each time it is given the same operands.

	Args:
		x: The array.
		axis: The axis to add along. Negative values count from the end.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into. It may be x.

	Returns:
		The partial sums, with the shape and the type of x.
	"""
	return _raw.cumulative_sum(x, axis, _resolve_context(context), out)

# -- rounding -----------------------------------------------------------

def floor(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Round an array down to integral values, element-wise."""
	return _raw.floor(x, _resolve_context(context), out)

def ceil(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Round an array up to integral values, element-wise."""
	return _raw.ceil(x, _resolve_context(context), out)

def trunc(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Round an array towards zero, element-wise."""
	return _raw.trunc(x, _resolve_context(context), out)

def round(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Round an array to the nearest integral values, element-wise."""
	return _raw.round(x, _resolve_context(context), out)

# -- selection ----------------------------------------------------------

def where(
	condition: Array, x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Pick x where the condition holds and y elsewhere, element-wise."""
	return _raw.where(condition, x, y, _resolve_context(context), out)

def clip(
	x: Array, lower: Array, upper: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Clamp an array between lower and upper bounds, element-wise."""
	return _raw.clip(x, lower, upper, _resolve_context(context), out)

def maximum(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise maximum of two arrays."""
	return _raw.maximum(x, y, _resolve_context(context), out)

def minimum(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise minimum of two arrays."""
	return _raw.minimum(x, y, _resolve_context(context), out)

# -- sorting ------------------------------------------------------------

def sort(
	x: Array,
	axis: int,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Sort the elements of an array along one axis.

	The result holds the elements of x along the axis in increasing order.

	A not-a-number goes after every number. Elements that compare equal,
	such as zeros of opposite signs, keep the order they have in x, and so
	do the not-a-numbers.

	Args:
		x: The array to sort. It has any type but a complex one.
		axis: The axis to sort along. Negative values count from the end.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into. It may be x.

	Returns:
		The sorted array, with the shape and the type of x.
	"""
	return _raw.sort(x, axis, _resolve_context(context), out)

def argsort(
	x: Array,
	axis: int,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Locate the elements of an array along one axis in increasing order.

	The result holds the positions of the elements of x along the axis, in
	the order sort puts them: take_along_axis of x at them is the sorted
	array.

	A not-a-number goes after every number, and among equal elements the one
	at the smaller position comes first.

	Args:
		x: The array to locate the elements of. It has any type but a
			complex one.
		axis: The axis to sort along. Negative values count from the end.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into. It may be x, when that is
			an int64 array.

	Returns:
		The positions, an int64 array of the shape of x.
	"""
	return _raw.argsort(x, axis, _resolve_context(context), out)

def top_k(
	x: Array, k: int,
	axis: int,
	context: ExecutionContext | None = None,
	values_out: Array | None = None,
	indices_out: Array | None = None
) -> tuple[Array, Array]:
	"""Select the largest elements of an array along one axis.

	Along the axis x holds n elements and both results hold k. The values
	are the k largest elements of x along the axis, in decreasing order.
	The indices are their positions along the axis.

	Among equal elements the one at the smaller position comes first. A
	not-a-number counts as larger than every number, as in argmax.

	Args:
		x: The array to select from. It has any type but a complex one.
		k: The number of elements to select along the axis, at most n.
			Zero gives results without elements.
		axis: The axis to select along. Negative values count from the end.
		context: The execution context. Defaults to the active one.
		values_out: An array to write the values into.
		indices_out: An array to write the indices into.

	Returns:
		The values, with the type of x, and the indices, an int64 array.
	"""
	return _raw.top_k(
		x, k, axis, _resolve_context(context), values_out, indices_out
	)

# -- trigonometric ------------------------------------------------------

def sin(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise sine of an array."""
	return _raw.sin(x, _resolve_context(context), out)

def cos(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise cosine of an array."""
	return _raw.cos(x, _resolve_context(context), out)

def tan(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise tangent of an array."""
	return _raw.tan(x, _resolve_context(context), out)

def asin(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise inverse sine of an array."""
	return _raw.asin(x, _resolve_context(context), out)

def acos(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise inverse cosine of an array."""
	return _raw.acos(x, _resolve_context(context), out)

def atan(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise inverse tangent of an array."""
	return _raw.atan(x, _resolve_context(context), out)

def sinh(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise hyperbolic sine of an array."""
	return _raw.sinh(x, _resolve_context(context), out)

def cosh(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise hyperbolic cosine of an array."""
	return _raw.cosh(x, _resolve_context(context), out)

def tanh(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise hyperbolic tangent of an array."""
	return _raw.tanh(x, _resolve_context(context), out)

def asinh(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise inverse hyperbolic sine of an array."""
	return _raw.asinh(x, _resolve_context(context), out)

def acosh(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise inverse hyperbolic cosine of an array."""
	return _raw.acosh(x, _resolve_context(context), out)

def atanh(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise inverse hyperbolic tangent of an array."""
	return _raw.atanh(x, _resolve_context(context), out)

def atan2(
	y: Array, x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise angle of the point (x, y)."""
	return _raw.atan2(y, x, _resolve_context(context), out)

def hypot(
	x: Array, y: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Compute the element-wise length of the hypotenuse."""
	return _raw.hypot(x, y, _resolve_context(context), out)

def degrees(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Convert an array from radians to degrees, element-wise."""
	return _raw.degrees(x, _resolve_context(context), out)

def radians(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Convert an array from degrees to radians, element-wise."""
	return _raw.radians(x, _resolve_context(context), out)

def sincos(
	x: Array,
	context: ExecutionContext | None = None,
	sine: Array | None = None,
	cosine: Array | None = None
) -> tuple[Array, Array]:
	"""Compute the element-wise sine and cosine of an array at once.

	Args:
		x: The array.
		context: The execution context. Defaults to the active one.
		sine: An array to write the sine into.
		cosine: An array to write the cosine into.

	Returns:
		The sine and the cosine.
	"""
	return _raw.sincos(x, _resolve_context(context), sine, cosine)

# -- view ---------------------------------------------------------------

_Subscript = int | slice | types.EllipsisType | None
_ResolvedSubscript = int | Slice | types.EllipsisType | None

def _resolve_slice(subscript: slice, extent: int) -> Slice:
	start, stop, step = subscript.indices(extent)
	count = len(range(start, stop, step))
	if count == 0:
		start = 0
	return Slice(start, count, step)

def _resolve_subscripts(
	shape: tuple[int, ...],
	subscripts: _Subscript | tuple[_Subscript, ...]
) -> list[_ResolvedSubscript]:
	if not isinstance(subscripts, tuple):
		subscripts = (subscripts,)

	addressed = len(
		[s for s in subscripts if s is not None and s is not Ellipsis]
	)
	if addressed > len(shape):
		raise ValueError(
			f"{addressed} subscripts address axes of an array of "
			f"{len(shape)} axes."
		)

	resolved: list[_ResolvedSubscript] = []
	axis = 0
	ellipsis_seen = False
	for subscript in subscripts:
		if subscript is Ellipsis:
			if not ellipsis_seen:
				axis += len(shape) - addressed
			ellipsis_seen = True
			resolved.append(subscript)
		elif subscript is None:
			resolved.append(subscript)
		elif isinstance(subscript, slice):
			resolved.append(_resolve_slice(subscript, shape[axis]))
			axis += 1
		else:
			resolved.append(subscript)
			axis += 1
	return resolved

def subarray(
	input: Array,
	subscripts: _Subscript | tuple[_Subscript, ...]
) -> Array:
	"""View a rectangular part of an array.

	Nothing is computed and nothing is allocated: the result aliases
	`input`, and writing through it writes into `input`.

	The subscripts are those of Python's indexing: an int indexes an axis
	away, a slice keeps part of one, `...` stands for every axis not
	otherwise addressed, and None introduces a new axis of one element.
	Axes left unaddressed are kept whole.

	Args:
		input: The array.
		subscripts: One subscript, or a tuple of them.

	Returns:
		A view of the selected part of `input`.

	Raises:
		ValueError: More subscripts address an axis than `input` has, or
			`...` appears twice.
		IndexError: An index falls outside its axis.
	"""
	return _raw.subarray(
		input, _resolve_subscripts(input.shape, subscripts)
	)

# -- reshaping ------------------------------------------------------------

def transpose(x: Array) -> Array:
	"""View an array with its axes reversed."""
	return _raw.transpose(x)

def permute_axes(x: Array, order: Sequence[int]) -> Array:
	"""View an array with its axes reordered.

	Axis i of the result is axis order[i] of x.
	"""
	return _raw.permute_axes(x, list(order))

def swap_axes(x: Array, axis1: int, axis2: int) -> Array:
	"""View an array with two of its axes exchanged."""
	return _raw.swap_axes(x, axis1, axis2)

def matrix_transpose(x: Array) -> Array:
	"""View an array with its last two axes exchanged."""
	return _raw.matrix_transpose(x)

def move_axis(x: Array, source: int, destination: int) -> Array:
	"""View an array with one axis moved to another position."""
	return _raw.move_axis(x, source, destination)

def matrix_diagonal(x: Array, axis1: int = -2, axis2: int = -1) -> Array:
	"""View the diagonal of the matrices spanned by two axes.

	Both axes are removed and the diagonal is appended as the last axis.
	"""
	return _raw.matrix_diagonal(x, axis1, axis2)

def squeeze(x: Array, axes: Sequence[int] | None = None) -> Array:
	"""View an array without axes of extent one.

	Args:
		x: The array.
		axes: The axes to remove, each of extent one. Negative values count
			from the end. Defaults to every axis of extent one.

	Returns:
		A view of x.
	"""
	if axes is None:
		return _raw.squeeze(x)
	return _raw.squeeze(x, list(axes))

def expand_dims(x: Array, axis: int) -> Array:
	"""View an array with an axis of extent one inserted at axis."""
	return _raw.expand_dims(x, axis)

def broadcast_to(x: Array, extents: Sequence[int]) -> Array:
	"""View an array as broadcast to the given extents."""
	return _raw.broadcast_to(x, list(extents))

def reshape(
	x: Array, extents: Sequence[int],
	context: ExecutionContext | None = None
) -> Array:
	"""Give an array other extents, as a view when its layout allows it.

	Otherwise it behaves like reshape_copy.
	"""
	return _raw.reshape(x, list(extents), _resolve_context(context))

def reshape_copy(
	x: Array, extents: Sequence[int],
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Give an array other extents, returning a copy."""
	return _raw.reshape_copy(
		x, list(extents), _resolve_context(context), out
	)

def flatten(
	x: Array,
	context: ExecutionContext | None = None
) -> Array:
	"""Collapse an array into one axis, as a view when its layout allows it.

	Otherwise it behaves like flatten_copy.
	"""
	return _raw.flatten(x, _resolve_context(context))

def flatten_copy(
	x: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Collapse an array into one axis, returning a copy."""
	return _raw.flatten_copy(x, _resolve_context(context), out)
