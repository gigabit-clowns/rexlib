# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

PIXEL_SIZE = 1.5

SKEWED = numpy.array(
	[
		[0.62, -0.71, 0.48, 1.3],
		[0.55, 0.83, -0.21, -0.7],
		[-0.37, 0.12, 0.94, 0.0],
	]
)

@pytest.mark.parametrize("n", [7, 8])
@pytest.mark.parametrize("dtype", [numpy.float32, numpy.float64])
def test_match_ctf_slices_likelihood_scores_as_its_constituents(
	n, dtype, __setup_context
):
	operands = __setup_operands(n, dtype)
	log_prior = numpy.random.default_rng(1).normal(size=(2, 3, 2)).astype(dtype)

	result = __match(log_prior, operands, __setup_context)

	assert isinstance(result, rexlib.Array)
	values = numpy.asarray(result)
	assert values.dtype == dtype
	assert values.shape == (2, 3, 2)
	expected = log_prior + __scores(n, operands, __setup_context)
	tolerance = 1e-3 if dtype == numpy.float32 else 1e-9
	assert numpy.allclose(values, expected, rtol=tolerance, atol=tolerance)

def test_match_ctf_slices_likelihood_sums_the_axes_the_prior_lacks(
	__setup_context,
):
	n = 8
	operands = __setup_operands(n, numpy.float64)
	log_prior = numpy.array([[0.5], [-1.0], [2.0]])

	result = __match(log_prior, operands, __setup_context)

	scores = __scores(n, operands, __setup_context)
	expected = log_prior + scores.sum(axis=(0, 2))[:, None]
	assert numpy.asarray(result).shape == (3, 1)
	assert numpy.allclose(numpy.asarray(result), expected)

def test_match_ctf_slices_likelihood_leaves_a_masked_hypothesis(
	__setup_context,
):
	n = 7
	operands = __setup_operands(n, numpy.float64)
	log_prior = numpy.zeros((2, 3, 2))
	scored = numpy.asarray(__match(log_prior, operands, __setup_context))
	masked_prior = log_prior.copy()
	masked_prior[1, 2, 0] = -numpy.inf
	masked_prior[0, :, 1] = -numpy.inf

	result = numpy.asarray(__match(masked_prior, operands, __setup_context))

	masked = numpy.isneginf(masked_prior)
	assert numpy.all(numpy.isneginf(result[masked]))
	assert numpy.array_equal(result[~masked], scored[~masked])

def test_match_ctf_slices_likelihood_updates_the_prior_in_place(
	__setup_context,
):
	n = 8
	operands = __setup_operands(n, numpy.float64)
	memory = numpy.full((2, 3, 2), 0.25)
	expected = numpy.asarray(__match(memory.copy(), operands, __setup_context))
	log_prior = rexlib.from_dlpack(memory)

	__match(log_prior, operands, __setup_context, out=log_prior)

	assert numpy.array_equal(memory, expected)

def test_match_ctf_slices_likelihood_uses_the_active_context():
	n = 4
	images = numpy.ones((n, n // 2 + 1), dtype=numpy.complex128)
	volumes = numpy.zeros((n, n, n // 2 + 1), dtype=numpy.complex128)

	with rexlib.device("cpu"):
		result = rexlib.em.match_ctf_slices_likelihood(
			log_prior=rexlib.from_dlpack(numpy.array(3.0)),
			images=rexlib.from_dlpack(images),
			volumes=rexlib.from_dlpack(volumes),
			transforms=rexlib.from_dlpack(SKEWED.copy()),
			shifts=rexlib.from_dlpack(numpy.zeros(2)),
			ctf=rexlib.from_dlpack(numpy.array([15000.0, 15000.0, 0.0, 0.0])),
			radial_weights=rexlib.from_dlpack(numpy.ones(n // 2 + 1)),
			window=rexlib.em.GriddingWindow.linear(),
			optics=__setup_optics(),
			pixel_size=PIXEL_SIZE
		)

	assert numpy.asarray(result) == 3.0

@pytest.mark.parametrize(
	"precision", ["exact", rexlib.em.WeightPrecision.exact]
)
def test_match_ctf_slices_likelihood_weighs_exactly_unless_told_otherwise(
	precision, __setup_context
):
	n = 8
	operands = __setup_operands(n, numpy.float64)
	log_prior = numpy.zeros((2, 3, 2))

	default = __match(log_prior, operands, __setup_context)
	named = __match(
		log_prior, operands, __setup_context, weight_precision=precision
	)

	assert numpy.array_equal(numpy.asarray(default), numpy.asarray(named))

@pytest.mark.parametrize(
	"precision", ["coarse", rexlib.em.WeightPrecision.coarse]
)
def test_match_ctf_slices_likelihood_accepts_coarse_weights(
	precision, __setup_context,
):
	n = 8
	operands = __setup_operands(n, numpy.float64)
	log_prior = numpy.zeros((2, 3, 2))

	exact = __match(log_prior, operands, __setup_context)
	coarse = __match(
		log_prior, operands, __setup_context, weight_precision=precision
	)

	# The CPU weighs every voxel exactly, which the contract allows.
	assert numpy.array_equal(numpy.asarray(exact), numpy.asarray(coarse))

def test_match_ctf_slices_likelihood_rejects_an_unknown_weight_precision(
	__setup_context
):
	operands = __setup_operands(8, numpy.float64)

	with pytest.raises(KeyError):
		__match(
			numpy.zeros((2, 3, 2)),
			operands,
			__setup_context,
			weight_precision="fine"
		)

@pytest.mark.parametrize(
	("name", "value"),
	[
		("images", numpy.zeros((8, 4), dtype=numpy.complex128)),
		("volumes", numpy.zeros((16, 12, 9), dtype=numpy.complex128)),
		("transforms", numpy.zeros((4, 4))),
		("shifts", numpy.zeros(3)),
		("ctf", numpy.zeros(3)),
		("radial_weights", numpy.zeros(4)),
		("shifts", numpy.zeros(2, dtype=numpy.float32)),
		("images", numpy.zeros((8, 5))),
		("pixel_size", 0.0),
	]
)
def test_match_ctf_slices_likelihood_rejects_mismatched_arguments(
	name, value, __setup_context
):
	arguments = {
		"log_prior": numpy.zeros(2),
		"images": numpy.zeros((8, 5), dtype=numpy.complex128),
		"volumes": numpy.zeros((16, 16, 9), dtype=numpy.complex128),
		"transforms": numpy.zeros((3, 4)),
		"shifts": numpy.zeros((2, 2)),
		"ctf": numpy.zeros(4),
		"radial_weights": numpy.zeros(5),
		"pixel_size": PIXEL_SIZE,
	}
	arguments[name] = value
	pixel_size = arguments.pop("pixel_size")
	operands = [rexlib.from_dlpack(array) for array in arguments.values()]
	window = rexlib.em.GriddingWindow.linear()
	optics = __setup_optics()

	with pytest.raises(ValueError):
		rexlib.em.match_ctf_slices_likelihood(
			*operands, window, optics, pixel_size, __setup_context
		)

@pytest.mark.parametrize("n", [7, 8])
@pytest.mark.parametrize("dtype", [numpy.float32, numpy.float64])
def test_correlate_ctf_slices_sums_each_shell_as_its_constituents(
	n, dtype, __setup_context
):
	operands = __setup_operands(n, dtype)
	rng = numpy.random.default_rng(3)
	cross = rng.normal(size=(2, 3, 2, n // 2 + 1)).astype(dtype)
	power = rng.normal(size=(2, 3, 2, n // 2 + 1)).astype(dtype)
	weights = rng.uniform(-1, 2, size=(2, 3, 2)).astype(dtype)

	result = __correlate(cross, power, weights, operands, __setup_context)

	assert isinstance(result, tuple)
	assert all(isinstance(sums, rexlib.Array) for sums in result)
	cross_terms, power_terms = __shell_terms(n, operands, __setup_context)
	tolerance = 1e-3 if dtype == numpy.float32 else 1e-9
	for sums, start, terms in (
		(result[0], cross, cross_terms),
		(result[1], power, power_terms),
	):
		values = numpy.asarray(sums)
		assert values.dtype == dtype
		assert values.shape == (2, 3, 2, n // 2 + 1)
		expected = start + weights[..., None] * terms
		assert numpy.allclose(values, expected, rtol=tolerance, atol=tolerance)

def test_correlate_ctf_slices_agrees_with_match_ctf_slices_likelihood(
	__setup_context,
):
	n = 8
	operands = __setup_operands(n, numpy.float64)
	zeros = numpy.zeros((2, 3, 2, n // 2 + 1))

	cross, power = __correlate(
		zeros, zeros, numpy.ones((2, 3, 2)), operands, __setup_context
	)

	scores = numpy.asarray(
		__match(numpy.zeros((2, 3, 2)), operands, __setup_context)
	)
	rebuilt = (2 * numpy.asarray(cross) - numpy.asarray(power)).sum(axis=-1)
	assert numpy.allclose(rebuilt, scores)

def test_correlate_ctf_slices_sums_the_axes_its_sums_lack(__setup_context):
	n = 8
	operands = __setup_operands(n, numpy.float64)
	start = numpy.arange(3.0 * (n // 2 + 1)).reshape(3, 1, n // 2 + 1)
	weights = numpy.random.default_rng(4).uniform(0.5, 2, size=(2, 3, 2))

	cross, power = __correlate(
		start, -start, weights, operands, __setup_context
	)

	cross_terms, power_terms = __shell_terms(n, operands, __setup_context)
	weighted = weights[..., None]
	assert numpy.asarray(cross).shape == (3, 1, n // 2 + 1)
	assert numpy.allclose(
		numpy.asarray(cross),
		start + (weighted * cross_terms).sum(axis=(0, 2))[:, None]
	)
	assert numpy.allclose(
		numpy.asarray(power),
		-start + (weighted * power_terms).sum(axis=(0, 2))[:, None]
	)

def test_correlate_ctf_slices_skips_a_hypothesis_of_weight_zero(
	__setup_context
):
	n = 7
	operands = __setup_operands(n, numpy.float64)
	start = numpy.full((2, 3, 2, n // 2 + 1), 0.25)
	weights = numpy.ones((2, 3, 2))
	weights[1] = 0
	weights[0, 2, 1] = -0.0
	expected = [
		numpy.asarray(sums)
		for sums in __correlate(
			start, start, weights, operands, __setup_context
		)
	]
	operands["images"][1] = numpy.nan

	result = __correlate(start, start, weights, operands, __setup_context)

	skipped = weights == 0
	for sums, reference in zip(result, expected, strict=True):
		values = numpy.asarray(sums)
		assert numpy.array_equal(values, reference)
		assert numpy.all(values[skipped] == 0.25)
		assert numpy.all(values[~skipped][:, 1] != 0.25)

def test_correlate_ctf_slices_updates_its_sums_in_place(__setup_context):
	n = 8
	operands = __setup_operands(n, numpy.float64)
	cross_memory = numpy.full((2, 3, 2, n // 2 + 1), 0.25)
	power_memory = numpy.full((2, 3, 2, n // 2 + 1), -0.5)
	weights = numpy.full((2, 3, 2), 1.5)
	expected = [
		numpy.asarray(sums)
		for sums in __correlate(
			cross_memory.copy(),
			power_memory.copy(),
			weights,
			operands,
			__setup_context
		)
	]
	cross = rexlib.from_dlpack(cross_memory)
	power = rexlib.from_dlpack(power_memory)

	__correlate(
		cross,
		power,
		weights,
		operands,
		__setup_context,
		cross_out=cross,
		power_out=power
	)

	assert numpy.array_equal(cross_memory, expected[0])
	assert numpy.array_equal(power_memory, expected[1])

def test_correlate_ctf_slices_uses_the_active_context():
	n = 4
	images = numpy.ones((n, n // 2 + 1), dtype=numpy.complex128)
	volumes = numpy.zeros((n, n, n // 2 + 1), dtype=numpy.complex128)

	with rexlib.device("cpu"):
		cross, power = rexlib.em.correlate_ctf_slices(
			cross=rexlib.from_dlpack(numpy.full(n // 2 + 1, 3.0)),
			power=rexlib.from_dlpack(numpy.full(n // 2 + 1, 5.0)),
			images=rexlib.from_dlpack(images),
			volumes=rexlib.from_dlpack(volumes),
			transforms=rexlib.from_dlpack(SKEWED.copy()),
			shifts=rexlib.from_dlpack(numpy.zeros(2)),
			ctf=rexlib.from_dlpack(numpy.array([15000.0, 15000.0, 0.0, 0.0])),
			weights=rexlib.from_dlpack(numpy.array(2.0)),
			radial_weights=rexlib.from_dlpack(numpy.ones(n // 2 + 1)),
			window=rexlib.em.GriddingWindow.linear(),
			optics=__setup_optics(),
			pixel_size=PIXEL_SIZE
		)

	assert numpy.all(numpy.asarray(cross) == 3.0)
	assert numpy.all(numpy.asarray(power) == 5.0)

@pytest.mark.parametrize(
	"precision", ["exact", rexlib.em.WeightPrecision.exact]
)
def test_correlate_ctf_slices_weighs_exactly_unless_told_otherwise(
	precision, __setup_context
):
	n = 8
	operands = __setup_operands(n, numpy.float64)
	zeros = __zero_sums(n)
	weights = numpy.ones((2, 3, 2))

	default = __correlate(zeros, zeros, weights, operands, __setup_context)
	named = __correlate(
		zeros,
		zeros,
		weights,
		operands,
		__setup_context,
		weight_precision=precision
	)

	for expected, actual in zip(default, named, strict=True):
		assert numpy.array_equal(
			numpy.asarray(expected), numpy.asarray(actual)
		)

@pytest.mark.parametrize(
	"precision", ["coarse", rexlib.em.WeightPrecision.coarse]
)
def test_correlate_ctf_slices_accepts_coarse_weights(
	precision, __setup_context
):
	n = 8
	operands = __setup_operands(n, numpy.float64)
	zeros = __zero_sums(n)
	weights = numpy.ones((2, 3, 2))

	exact = __correlate(zeros, zeros, weights, operands, __setup_context)
	coarse = __correlate(
		zeros,
		zeros,
		weights,
		operands,
		__setup_context,
		weight_precision=precision
	)

	# The CPU weighs every voxel exactly, which the contract allows.
	for expected, actual in zip(exact, coarse, strict=True):
		assert numpy.array_equal(
			numpy.asarray(expected), numpy.asarray(actual)
		)

def test_correlate_ctf_slices_rejects_an_unknown_weight_precision(
	__setup_context
):
	n = 8
	operands = __setup_operands(n, numpy.float64)
	zeros = __zero_sums(n)

	with pytest.raises(KeyError):
		__correlate(
			zeros,
			zeros,
			numpy.ones((2, 3, 2)),
			operands,
			__setup_context,
			weight_precision="fine"
		)

@pytest.mark.parametrize(
	("name", "value"),
	[
		("power", numpy.zeros(4)),
		("images", numpy.zeros((8, 4), dtype=numpy.complex128)),
		("volumes", numpy.zeros((16, 12, 9), dtype=numpy.complex128)),
		("transforms", numpy.zeros((4, 4))),
		("shifts", numpy.zeros(3)),
		("ctf", numpy.zeros(3)),
		("radial_weights", numpy.zeros(4)),
		("weights", numpy.zeros(2, dtype=numpy.float32)),
		("images", numpy.zeros((8, 5))),
		("pixel_size", 0.0),
	]
)
def test_correlate_ctf_slices_rejects_mismatched_arguments(
	name, value, __setup_context
):
	arguments = {
		"cross": numpy.zeros((2, 5)),
		"power": numpy.zeros((2, 5)),
		"images": numpy.zeros((8, 5), dtype=numpy.complex128),
		"volumes": numpy.zeros((16, 16, 9), dtype=numpy.complex128),
		"transforms": numpy.zeros((3, 4)),
		"shifts": numpy.zeros((2, 2)),
		"ctf": numpy.zeros(4),
		"weights": numpy.zeros(2),
		"radial_weights": numpy.zeros(5),
		"pixel_size": PIXEL_SIZE,
	}
	arguments[name] = value
	pixel_size = arguments.pop("pixel_size")
	operands = [rexlib.from_dlpack(array) for array in arguments.values()]
	window = rexlib.em.GriddingWindow.linear()
	optics = __setup_optics()

	with pytest.raises(ValueError):
		rexlib.em.correlate_ctf_slices(
			*operands, window, optics, pixel_size, __setup_context
		)

@pytest.mark.parametrize("weigh", [False, True])
@pytest.mark.parametrize("dtype", [numpy.float32, numpy.float64])
def test_match_slices_likelihood_scores_as_its_constituents(
	weigh, dtype, __setup_context
):
	n = 8
	operands, transfer = __setup_transferred_operands(n, dtype, weigh)
	log_prior = numpy.random.default_rng(5).normal(size=(2, 3, 2)).astype(dtype)

	result = __match_transferred(log_prior, operands, __setup_context)

	assert isinstance(result, rexlib.Array)
	values = numpy.asarray(result)
	assert values.dtype == dtype
	assert values.shape == (2, 3, 2)
	cross, power = __shell_terms(n, operands, __setup_context, transfer)
	expected = log_prior + (2 * cross - power).sum(axis=-1)
	tolerance = 1e-3 if dtype == numpy.float32 else 1e-9
	assert numpy.allclose(values, expected, rtol=tolerance, atol=tolerance)

@pytest.mark.parametrize("weigh", [False, True])
@pytest.mark.parametrize("dtype", [numpy.float32, numpy.float64])
def test_correlate_slices_sums_each_shell_as_its_constituents(
	weigh, dtype, __setup_context
):
	n = 7
	operands, transfer = __setup_transferred_operands(n, dtype, weigh)
	rng = numpy.random.default_rng(6)
	cross = rng.normal(size=(2, 1, 1, n // 2 + 1)).astype(dtype)
	power = rng.normal(size=(2, 1, 1, n // 2 + 1)).astype(dtype)
	weights = rng.uniform(-1, 2, size=(2, 3, 2)).astype(dtype)

	result = __correlate_transferred(
		cross, power, weights, operands, __setup_context
	)

	terms = __shell_terms(n, operands, __setup_context, transfer)
	tolerance = 1e-3 if dtype == numpy.float32 else 1e-9
	for sums, start, added in zip(result, (cross, power), terms, strict=True):
		values = numpy.asarray(sums)
		assert values.dtype == dtype
		expected = start + (weights[..., None] * added).sum(
			axis=(1, 2), keepdims=True
		)
		assert numpy.allclose(values, expected, rtol=tolerance, atol=tolerance)

@pytest.mark.parametrize("weigh", [False, True])
def test_match_and_correlate_slices_write_into_out(weigh, __setup_context):
	n = 8
	operands, _ = __setup_transferred_operands(n, numpy.float64, weigh)
	memory = numpy.full((2, 3, 2), 0.25)
	expected_scores = numpy.asarray(
		__match_transferred(memory.copy(), operands, __setup_context)
	)
	log_prior = rexlib.from_dlpack(memory)
	cross_memory = __zero_sums(n)
	power_memory = __zero_sums(n)
	weights = numpy.ones((2, 3, 2))
	expected_sums = [
		numpy.asarray(sums)
		for sums in __correlate_transferred(
			__zero_sums(n), __zero_sums(n), weights, operands, __setup_context
		)
	]
	cross = rexlib.from_dlpack(cross_memory)
	power = rexlib.from_dlpack(power_memory)

	__match_transferred(log_prior, operands, __setup_context, out=log_prior)
	__correlate_transferred(
		cross,
		power,
		weights,
		operands,
		__setup_context,
		cross_out=cross,
		power_out=power
	)

	assert numpy.array_equal(memory, expected_scores)
	assert numpy.array_equal(cross_memory, expected_sums[0])
	assert numpy.array_equal(power_memory, expected_sums[1])

@pytest.mark.parametrize("weigh", [False, True])
@pytest.mark.parametrize(
	"precision", ["coarse", rexlib.em.WeightPrecision.coarse]
)
def test_match_and_correlate_slices_accept_coarse_weights(
	weigh, precision, __setup_context
):
	n = 8
	operands, _ = __setup_transferred_operands(n, numpy.float64, weigh)
	zeros = __zero_sums(n)
	weights = numpy.ones((2, 3, 2))

	exact = (
		__match_transferred(weights, operands, __setup_context),
		*__correlate_transferred(
			zeros, zeros, weights, operands, __setup_context
		),
	)
	coarse = (
		__match_transferred(
			weights, operands, __setup_context, weight_precision=precision
		),
		*__correlate_transferred(
			zeros,
			zeros,
			weights,
			operands,
			__setup_context,
			weight_precision=precision
		),
	)

	# The CPU weighs every voxel exactly, which the contract allows.
	for expected, actual in zip(exact, coarse, strict=True):
		assert numpy.array_equal(
			numpy.asarray(expected), numpy.asarray(actual)
		)

def test_match_and_correlate_slices_use_the_active_context():
	n = 4
	h = n // 2 + 1
	operands = {
		"images": rexlib.from_dlpack(numpy.ones((n, h), numpy.complex128)),
		"volumes": rexlib.from_dlpack(numpy.zeros((n, n, h), numpy.complex128)),
		"transforms": rexlib.from_dlpack(SKEWED.copy()),
		"shifts": rexlib.from_dlpack(numpy.zeros(2)),
		"radial_weights": rexlib.from_dlpack(numpy.ones(h)),
		"window": rexlib.em.GriddingWindow.linear(),
	}
	spectrum_weights = rexlib.from_dlpack(numpy.ones((n, h)))
	log_prior = rexlib.from_dlpack(numpy.array(3.0))
	sums = {
		"cross": rexlib.from_dlpack(numpy.full(h, 3.0)),
		"power": rexlib.from_dlpack(numpy.full(h, 5.0)),
		"weights": rexlib.from_dlpack(numpy.array(2.0)),
	}

	with rexlib.device("cpu"):
		plain = rexlib.em.match_slices_likelihood(
			log_prior=log_prior, **operands
		)
		weighted = rexlib.em.match_weighted_slices_likelihood(
			log_prior=log_prior, spectrum_weights=spectrum_weights, **operands
		)
		plain_sums = rexlib.em.correlate_slices(**sums, **operands)
		weighted_sums = rexlib.em.correlate_weighted_slices(
			spectrum_weights=spectrum_weights, **sums, **operands
		)

	assert numpy.asarray(plain) == 3.0
	assert numpy.asarray(weighted) == 3.0
	for cross, power in (plain_sums, weighted_sums):
		assert numpy.all(numpy.asarray(cross) == 3.0)
		assert numpy.all(numpy.asarray(power) == 5.0)

@pytest.mark.parametrize(
	"spectrum_weights",
	[
		numpy.zeros((8, 8)),
		numpy.zeros(4),
		numpy.zeros((8, 5), dtype=numpy.float32),
		numpy.zeros((8, 5), dtype=numpy.complex128),
	]
)
def test_match_and_correlate_weighted_slices_reject_mismatched_weights(
	spectrum_weights, __setup_context
):
	n = 8
	operands, _ = __setup_transferred_operands(n, numpy.float64, True)
	operands["spectrum_weights"] = spectrum_weights

	with pytest.raises(ValueError):
		__match_transferred(
			numpy.zeros((2, 3, 2)), operands, __setup_context
		)
	with pytest.raises(ValueError):
		__correlate_transferred(
			__zero_sums(n),
			__zero_sums(n),
			numpy.ones((2, 3, 2)),
			operands,
			__setup_context
		)

def __setup_transferred_operands(n, dtype, weigh):
	"""The operands of `__setup_operands` without a CTF, and the transfer.

	With spectrum weights in place of the CTF if told to, which are then the
	transfer, one image for each of the two images. The transfer is 1
	otherwise.
	"""
	operands = __setup_operands(n, dtype)
	del operands["ctf"]
	if not weigh:
		return operands, numpy.ones(1)
	transfer = numpy.random.default_rng(7).uniform(
		-1, 1, size=(2, 1, 1, n, n // 2 + 1)
	)
	operands["spectrum_weights"] = transfer.astype(dtype)
	return operands, transfer

def __setup_arrays(arrays):
	return {
		name: array if isinstance(array, rexlib.Array)
		else rexlib.from_dlpack(array)
		for name, array in arrays.items()
	}

def __match_transferred(log_prior, operands, context, **options):
	match = (
		rexlib.em.match_weighted_slices_likelihood
		if "spectrum_weights" in operands
		else rexlib.em.match_slices_likelihood
	)
	return match(
		**__setup_arrays({"log_prior": log_prior, **operands}),
		window=rexlib.em.GriddingWindow.linear(),
		context=context,
		**options
	)

def __correlate_transferred(
	cross, power, weights, operands, context, **options
):
	correlate = (
		rexlib.em.correlate_weighted_slices
		if "spectrum_weights" in operands
		else rexlib.em.correlate_slices
	)
	return correlate(
		**__setup_arrays(
			{"cross": cross, "power": power, "weights": weights, **operands}
		),
		window=rexlib.em.GriddingWindow.linear(),
		context=context,
		**options
	)

def __setup_operands(n, dtype):
	"""Two images, three transforms and two shifts, as NumPy arrays.

	The batch axes of the hypotheses are (image, transform, shift).
	"""
	rng = numpy.random.default_rng(2)
	complex_dtype = numpy.result_type(dtype, numpy.complex64)
	transforms = numpy.stack([SKEWED, SKEWED[[1, 0, 2]], SKEWED[[2, 1, 0]]])
	radial = rng.uniform(0.5, 1.5, size=n // 2 + 1)
	radial[2] = 0
	return {
		"images": numpy.fft.rfft2(rng.normal(size=(2, 1, 1, n, n))).astype(
			complex_dtype
		),
		"volumes": numpy.fft.rfftn(rng.normal(size=(2 * n,) * 3)).astype(
			complex_dtype
		),
		"transforms": transforms[:, None].astype(dtype),
		"shifts": numpy.array([[0.5, -1.25], [-2.0, 0.75]], dtype=dtype),
		"ctf": numpy.array(
			[[18000, 12000, 0.6, 0], [9000, 15000, -1.2, 0.3]], dtype=dtype
		)[:, None, None],
		"radial_weights": radial.astype(dtype),
	}

def __zero_sums(n):
	return numpy.zeros((2, 3, 2, n // 2 + 1))

def __setup_optics():
	return rexlib.em.CtfOptics(300, 2.7, 0.1)

def __match(log_prior, operands, context, out=None, **options):
	if not isinstance(log_prior, rexlib.Array):
		log_prior = rexlib.from_dlpack(log_prior)
	return rexlib.em.match_ctf_slices_likelihood(
		log_prior,
		*(rexlib.from_dlpack(array) for array in operands.values()),
		rexlib.em.GriddingWindow.linear(),
		__setup_optics(),
		PIXEL_SIZE,
		context,
		out=out,
		**options
	)

def __correlate(
	cross,
	power,
	weights,
	operands,
	context,
	cross_out=None,
	power_out=None,
	**options
):
	arrays = [
		cross,
		power,
		operands["images"],
		operands["volumes"],
		operands["transforms"],
		operands["shifts"],
		operands["ctf"],
		weights,
		operands["radial_weights"],
	]
	return rexlib.em.correlate_ctf_slices(
		*(
			array if isinstance(array, rexlib.Array)
			else rexlib.from_dlpack(array)
			for array in arrays
		),
		rexlib.em.GriddingWindow.linear(),
		__setup_optics(),
		PIXEL_SIZE,
		context,
		cross_out=cross_out,
		power_out=power_out,
		**options
	)

def __scores(n, operands, context):
	"""The score of every hypothesis, from extract_slices and ctf_2d.

	Computed in double precision, of shape (image, transform, shift).
	"""
	cross, power = __shell_terms(n, operands, context)
	return (2 * cross - power).sum(axis=-1)

def __shell_terms(n, operands, context, transfer=None):
	"""The cross and the power sum of every shell of every hypothesis.

	From extract_slices and the transfer, that of ctf_2d by default, in
	double precision, under a weight of 1. Each of shape (image, transform,
	shift, n // 2 + 1).
	"""
	moved = numpy.broadcast_to(
		operands["transforms"].astype(numpy.float64), (3, 2, 3, 4)
	).copy()
	moved[..., :2, 3] += operands["shifts"]
	slices = numpy.asarray(rexlib.em.extract_slices(
		rexlib.from_dlpack(operands["volumes"].astype(numpy.complex128)),
		rexlib.from_dlpack(moved),
		rexlib.from_dlpack(numpy.ones(n // 2 + 1)),
		n,
		rexlib.em.GriddingWindow.linear(),
		context
	))
	if transfer is None:
		transfer = numpy.asarray(rexlib.em.ctf_2d(
			rexlib.from_dlpack(operands["ctf"].astype(numpy.float64)),
			n,
			__setup_optics(),
			PIXEL_SIZE,
			context
		))

	k_y = (numpy.fft.fftfreq(n) * n)[:, None]
	k_x = numpy.fft.rfftfreq(n) * n
	shell = numpy.floor(numpy.hypot(k_x, k_y) + 0.5).astype(int)
	weights = numpy.where(
		shell <= n // 2,
		operands["radial_weights"][numpy.minimum(shell, n // 2)],
		0
	) * numpy.where(k_x == 0, 1, 2)

	# The slices broadcast to (image, transform, shift) with the images
	# and the transfers.
	projections = transfer * slices
	images = operands["images"].astype(numpy.complex128)
	cross = weights * (numpy.conj(projections) * images).real
	power = weights * numpy.abs(projections) ** 2
	in_shell = shell == numpy.arange(n // 2 + 1)[:, None, None]
	return tuple(
		numpy.stack(
			[numpy.sum(terms, axis=(-2, -1), where=mask) for mask in in_shell],
			axis=-1
		)
		for terms in (cross, power)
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
