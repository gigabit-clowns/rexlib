# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

def __logsumexp(x, axis=None, keepdims=False):
	return numpy.log(numpy.sum(numpy.exp(x), axis=axis, keepdims=keepdims))

REDUCTIONS = [
	(rexlib.sum, numpy.sum),
	(rexlib.product, numpy.prod),
	(rexlib.amin, numpy.amin),
	(rexlib.amax, numpy.amax),
	(rexlib.mean, numpy.mean),
	(rexlib.count_nonzero, numpy.count_nonzero),
	(rexlib.logsumexp, __logsumexp),
]

def __setup_values():
	return numpy.array(
		[[[1.0, -2.0, 0.0], [4.0, 0.5, -1.0]],
		[[3.0, 0.0, 2.5], [-6.0, 1.0, 2.0]]]
	)

@pytest.mark.parametrize(("operation", "expected"), REDUCTIONS)
def test_reduction_over_every_axis_matches_numpy(
	operation, expected, __setup_context
):
	x = __setup_values()

	result = operation(rexlib.from_dlpack(x), context=__setup_context)

	assert result.shape == ()
	assert numpy.allclose(numpy.asarray(result), expected(x))

@pytest.mark.parametrize(("operation", "expected"), REDUCTIONS)
@pytest.mark.parametrize("axes", [[0], [-1], [0, 2]])
@pytest.mark.parametrize("keep_dimensions", [False, True])
def test_reduction_along_axes_matches_numpy(
	operation, expected, axes, keep_dimensions, __setup_context
):
	x = __setup_values()

	result = operation(
		rexlib.from_dlpack(x), axes, keep_dimensions,
		context=__setup_context
	)

	reference = expected(x, axis=tuple(axes), keepdims=keep_dimensions)
	assert result.shape == numpy.shape(reference)
	assert numpy.allclose(numpy.asarray(result), reference)

def test_reduction_keeps_every_axis_without_axes(__setup_context):
	x = __setup_values()

	result = rexlib.sum(
		rexlib.from_dlpack(x), keep_dimensions=True, context=__setup_context
	)

	assert result.shape == (1, 1, 1)
	assert numpy.allclose(numpy.asarray(result), numpy.sum(x))

def test_reduction_over_no_axis_keeps_the_values(__setup_context):
	x = __setup_values()

	result = rexlib.sum(rexlib.from_dlpack(x), [], context=__setup_context)

	assert numpy.array_equal(numpy.asarray(result), x)

@pytest.mark.parametrize(
	("operation", "expected"),
	[(rexlib.all, numpy.all), (rexlib.any, numpy.any)]
)
def test_boolean_reduction_matches_numpy(
	operation, expected, __setup_context
):
	x = numpy.array([[True, False, True], [True, True, True]])

	along = operation(rexlib.from_dlpack(x), [1], context=__setup_context)
	whole = operation(rexlib.from_dlpack(x), context=__setup_context)

	assert numpy.array_equal(numpy.asarray(along), expected(x, axis=1))
	assert bool(numpy.asarray(whole)) == expected(x)

@pytest.mark.parametrize(
	("operation", "expected"),
	[(rexlib.argmin, numpy.argmin), (rexlib.argmax, numpy.argmax)]
)
def test_arg_reduction_matches_numpy(operation, expected, __setup_context):
	x = __setup_values()

	along = operation(rexlib.from_dlpack(x), [1], context=__setup_context)
	whole = operation(rexlib.from_dlpack(x), context=__setup_context)

	assert numpy.array_equal(numpy.asarray(along), expected(x, axis=1))
	assert int(numpy.asarray(whole)) == expected(x)

def test_reduction_takes_axes_from_any_sequence(__setup_context):
	x = __setup_values()

	result = rexlib.sum(
		rexlib.from_dlpack(x), (0, 1), context=__setup_context
	)

	assert numpy.allclose(numpy.asarray(result), numpy.sum(x, axis=(0, 1)))

def test_logsumexp_does_not_overflow(__setup_context):
	x = numpy.array(
		[[1000.0, 1000.0, 999.0], [-1000.0, -numpy.inf, -1001.0]],
		dtype=numpy.float32
	)

	result = rexlib.logsumexp(
		rexlib.from_dlpack(x), [1], context=__setup_context
	)

	reference = numpy.logaddexp.reduce(x.astype(numpy.float64), axis=1)
	assert numpy.asarray(result).dtype == numpy.float32
	assert numpy.allclose(numpy.asarray(result), reference, rtol=1e-6)

def test_logsumexp_writes_into_an_output(__setup_context):
	x = __setup_values()
	out = rexlib.from_dlpack(numpy.zeros((2, 3)))

	result = rexlib.logsumexp(
		rexlib.from_dlpack(x), [1], context=__setup_context, out=out
	)

	assert numpy.allclose(numpy.asarray(out), __logsumexp(x, axis=1))
	assert numpy.allclose(numpy.asarray(result), __logsumexp(x, axis=1))

@pytest.mark.parametrize("axis", [0, 1, 2, -1])
def test_cumulative_sum_matches_numpy(axis, __setup_context):
	x = __setup_values()

	result = rexlib.cumulative_sum(
		rexlib.from_dlpack(x), axis, context=__setup_context
	)

	assert result.shape == x.shape
	assert numpy.array_equal(numpy.asarray(result), numpy.cumsum(x, axis=axis))

def test_cumulative_sum_keeps_the_type(__setup_context):
	x = numpy.array([200, 100, 100], dtype=numpy.uint8)

	result = rexlib.cumulative_sum(
		rexlib.from_dlpack(x), 0, context=__setup_context
	)

	assert numpy.asarray(result).dtype == numpy.uint8
	assert numpy.array_equal(numpy.asarray(result), [200, 44, 144])

def test_cumulative_sum_writes_over_its_input(__setup_context):
	x = __setup_values()
	reference = numpy.cumsum(x, axis=1)
	values = rexlib.from_dlpack(x)

	result = rexlib.cumulative_sum(
		values, 1, context=__setup_context, out=values
	)

	assert numpy.array_equal(numpy.asarray(values), reference)
	assert numpy.array_equal(numpy.asarray(result), reference)

@pytest.fixture
def __setup_context():
	catalog = rexlib.ServiceCatalog()
	devices = rexlib.hardware.get_device_service(catalog)
	session = devices.create_device_session(
		rexlib.hardware.DeviceIndex('cpu', 0)
	)
	device_context = rexlib.hardware.DeviceContext(session)
	program_service = rexlib.dispatch.get_program_service(catalog)
	dispatcher = rexlib.dispatch.make_eager_dispatcher(program_service)
	return rexlib.dispatch.ExecutionContext(device_context, dispatcher)
