# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

def __setup_values(shape, seed=0):
	return numpy.random.default_rng(seed).normal(size=shape)

def test_matmul_matches_numpy(__setup_context):
	x = __setup_values((2, 3, 4))
	y = __setup_values((2, 4, 5), seed=1)

	result = rexlib.matmul(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y),
		context=__setup_context
	)

	assert numpy.allclose(numpy.asarray(result), numpy.matmul(x, y))

def test_matvec_matches_numpy(__setup_context):
	x = __setup_values((2, 3, 4))
	y = __setup_values((2, 4), seed=1)

	result = rexlib.matvec(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y),
		context=__setup_context
	)

	assert numpy.allclose(numpy.asarray(result), numpy.matvec(x, y))

def test_vecmat_matches_numpy(__setup_context):
	x = __setup_values((2, 3))
	y = __setup_values((2, 3, 4), seed=1)

	result = rexlib.vecmat(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y),
		context=__setup_context
	)

	assert numpy.allclose(numpy.asarray(result), numpy.vecmat(x, y))

def test_vecdot_contracts_the_last_axis_by_default(__setup_context):
	x = __setup_values((3, 4))
	y = __setup_values((3, 4), seed=1)

	result = rexlib.vecdot(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y),
		context=__setup_context
	)

	assert numpy.allclose(numpy.asarray(result), numpy.vecdot(x, y))

def test_vecdot_contracts_the_given_axis(__setup_context):
	x = __setup_values((3, 4))
	y = __setup_values((3, 4), seed=1)

	result = rexlib.vecdot(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y), axis=0,
		context=__setup_context
	)

	assert numpy.allclose(
		numpy.asarray(result), numpy.vecdot(x, y, axis=0)
	)

def test_cross_takes_the_last_axis_by_default(__setup_context):
	x = __setup_values((4, 3))
	y = __setup_values((4, 3), seed=1)

	result = rexlib.cross(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y),
		context=__setup_context
	)

	assert numpy.allclose(numpy.asarray(result), numpy.cross(x, y))

def test_cross_takes_the_given_axis(__setup_context):
	x = __setup_values((3, 4))
	y = __setup_values((3, 4), seed=1)

	result = rexlib.cross(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y), axis=0,
		context=__setup_context
	)

	assert numpy.allclose(
		numpy.asarray(result), numpy.cross(x, y, axis=0)
	)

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
