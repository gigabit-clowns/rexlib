# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

def test_make_key_holds_the_seed(__setup_context):
	key = rexlib.make_key(2**64 - 1, context=__setup_context)

	assert key.shape == ()
	assert numpy.asarray(key).dtype == numpy.uint64
	assert int(numpy.asarray(key)) == 2**64 - 1

def test_make_key_refuses_a_negative_seed(__setup_context):
	with pytest.raises(TypeError):
		rexlib.make_key(-1, context=__setup_context)

def test_entropy_seed_is_a_64_bit_integer():
	seed = rexlib.entropy_seed()

	assert isinstance(seed, int)
	assert 0 <= seed < 2**64

def test_split_key_appends_an_axis_of_count_keys(__setup_context):
	key = rexlib.make_key(7, context=__setup_context)

	keys = rexlib.split_key(key, 4, context=__setup_context)
	again = rexlib.split_key(key, 4, context=__setup_context)

	values = numpy.asarray(keys)
	assert keys.shape == (4,)
	assert len(set(values.tolist())) == 4
	assert numpy.array_equal(values, numpy.asarray(again))

def test_fold_in_key_derives_a_key_per_value(__setup_context):
	key = rexlib.make_key(7, context=__setup_context)
	data = numpy.array([0, 1, 2], dtype=numpy.uint64)

	keys = rexlib.fold_in_key(
		key, rexlib.from_dlpack(data), context=__setup_context
	)

	values = numpy.asarray(keys)
	assert keys.shape == (3,)
	assert len(set(values.tolist())) == 3
	assert 7 not in values.tolist()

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
