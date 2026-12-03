# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

def test_real_and_imag_view_the_parts_of_a_complex_array():
	x = numpy.array([1 + 2j, 3 - 4j, -5 + 6j])
	array = rexlib.from_dlpack(x)

	assert numpy.array_equal(numpy.asarray(rexlib.real(array)), x.real)
	assert numpy.array_equal(numpy.asarray(rexlib.imag(array)), x.imag)

def test_writing_through_real_writes_into_the_array():
	x = numpy.array([1 + 2j, 3 - 4j])
	array = rexlib.from_dlpack(x)

	numpy.asarray(rexlib.real(array))[:] = [7.0, 8.0]

	assert numpy.array_equal(x, numpy.array([7 + 2j, 8 - 4j]))

def test_view_outlives_its_array():
	view = rexlib.real(rexlib.from_dlpack(numpy.array([1 + 2j, 3 - 4j])))

	assert numpy.array_equal(numpy.asarray(view), [1.0, 3.0])

def test_real_of_a_real_array_is_the_array():
	x = numpy.array([1.0, 2.0])

	result = rexlib.real(rexlib.from_dlpack(x))

	assert numpy.array_equal(numpy.asarray(result), x)

def test_imag_refuses_a_real_array():
	with pytest.raises(ValueError, match="imag"):
		rexlib.imag(rexlib.from_dlpack(numpy.array([1.0, 2.0])))

def test_conjugate_matches_numpy(__setup_context):
	x = numpy.array([[1 + 2j, 3 - 4j], [0j, -1j]])

	result = rexlib.conjugate(rexlib.from_dlpack(x), context=__setup_context)

	assert numpy.array_equal(numpy.asarray(result), numpy.conjugate(x))

def test_angle_matches_numpy(__setup_context):
	x = numpy.array([1 + 1j, -1 + 0j, 0 - 2j, 3 + 0j])

	result = rexlib.angle(rexlib.from_dlpack(x), context=__setup_context)

	assert numpy.asarray(result).dtype == numpy.float64
	assert numpy.allclose(numpy.asarray(result), numpy.angle(x))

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
