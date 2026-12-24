# SPDX-License-Identifier: GPL-3.0-only

"""Electron microscopy operations with an optional, implicit context.

Wraps `rexlib._binding.em.functional`: same functions and parameter
order, but `context` defaults to the active one (see
`rexlib.get_active_execution_context`) instead of being required.
"""

from __future__ import annotations

from collections.abc import Sequence

from .._binding.dispatch import ExecutionContext
from .._binding.em import functional as _raw
from .._binding.em.ops.parameters import (
	CtfOptics,
	GriddingWindow,
	WeightPrecision,
)
from .._binding.hardware import MemoryResourceAffinity
from .._binding.ndarray import Array
from .._binding.numerical import NumericalType
from .._functional import _resolve_context, ones, zeros

# -- alignment ------------------------------------------------------------

def _resolve_precision(precision: str | WeightPrecision) -> WeightPrecision:
	if isinstance(precision, WeightPrecision):
		return precision
	return WeightPrecision[precision]

def correlate_ctf_slices(  # noqa: PLR0913, PLR0917
	cross: Array,
	power: Array,
	images: Array,
	volumes: Array,
	transforms: Array,
	shifts: Array,
	ctf: Array,
	weights: Array,
	radial_weights: Array,
	window: GriddingWindow,
	optics: CtfOptics,
	pixel_size: float,
	context: ExecutionContext | None = None,
	cross_out: Array | None = None,
	power_out: Array | None = None,
	*,
	weight_precision: str | WeightPrecision = "exact"
) -> tuple[Array, Array]:
	"""Correlate images with the slices of volumes, shell by shell.

	The hypotheses are those of `match_ctf_slices_likelihood`, each with a
	weight. With `P`, `X`, `r` and `m` as `match_ctf_slices_likelihood` defines
	them and `w` the weight of a hypothesis, the hypothesis adds
	`w r sum(m Re(conj(P) X))` to its element of `cross` and
	`w r sum(m |P|^2)` to its element of `power`, for every shell, the sums
	being over the frequencies of the shell. The shell of a frequency is
	its distance to the origin rounded to the nearest integer. See the
	documentation of `correlate_ctf_slices_operation` for the whole
	contract.

	Under weights of 1, `2 cross - power` added over the shells is what
	`match_ctf_slices_likelihood` adds to a prior. `cross / power` is the scale
	of the images against their projections.

	The sums along a batch axis that `cross` and `power` lack, or hold with
	one element, are added up. A hypothesis whose weight is 0 adds nothing
	and its arguments are not read. Pass `cross` and `power` as `cross_out`
	and `power_out` to update them in place.

	Args:
		cross: The sums of each shell the first result adds to, of shape
			`(..., n // 2 + 1)`. Of float32 or float64, the type of the
			results.
		power: The sums of each shell the second result adds to, of the
			shape of `cross`.
		images: The half spectra of the images, of shape
			`(..., n, n // 2 + 1)`. Of the complex type of `cross`.
		volumes: The half spectra of the volumes, of shape
			`(..., N, N, N // 2 + 1)`.
		transforms: The 3x4 transforms from a volume to its projection, of
			shape `(..., 3, 4)`.
		shifts: The translations `(x, y)` added to those of the transforms,
			in pixels, of shape `(..., 2)`.
		ctf: The defocus along and across the astigmatism, in angstroms,
			the angle of the astigmatism from the x axis and the phase
			shift, in radians, of shape `(..., 4)`.
		weights: The weight of each hypothesis, of shape `(...)`.
		radial_weights: The weight of each frequency shell, of shape
			`(..., n // 2 + 1)`. The shells after the last one that does
			not weigh 0 are not read.
		window: The window weighing the voxels around a sample.
		optics: The optics of the microscope.
		pixel_size: The size of a pixel of the images, in angstroms.
		context: The execution context. Defaults to the active one.
		cross_out: An array to write the first result into.
		power_out: An array to write the second result into.
		weight_precision: `"exact"`, or `"coarse"` to let the linear
			window weigh each voxel within `2 ** -6` of its weight where
			the backend has a faster way to, as in `extract_slices`; the
			results may then differ between backends and devices. Every
			other window is exact.

	Returns:
		`cross` and `power` plus the sums of the hypotheses.
	"""
	precision = _resolve_precision(weight_precision)
	return _raw.correlate_ctf_slices(
		cross,
		power,
		images,
		volumes,
		transforms,
		shifts,
		ctf,
		weights,
		radial_weights,
		window,
		optics,
		pixel_size,
		precision,
		_resolve_context(context),
		cross_out,
		power_out
	)

def correlate_slices(  # noqa: PLR0913, PLR0917
	cross: Array,
	power: Array,
	images: Array,
	volumes: Array,
	transforms: Array,
	shifts: Array,
	weights: Array,
	radial_weights: Array,
	window: GriddingWindow,
	context: ExecutionContext | None = None,
	cross_out: Array | None = None,
	power_out: Array | None = None,
	*,
	weight_precision: str | WeightPrecision = "exact"
) -> tuple[Array, Array]:
	"""Correlate images with the slices of volumes as they are.

	As `correlate_ctf_slices` without a CTF: the projection `P` of a
	hypothesis is the slice of the volume. Under weights of 1,
	`2 cross - power` added over the shells is what
	`match_slices_likelihood` adds to a prior.

	The sums along a batch axis that `cross` and `power` lack, or hold with
	one element, are added up. A hypothesis whose weight is 0 adds nothing
	and its arguments are not read. Pass `cross` and `power` as `cross_out`
	and `power_out` to update them in place.

	Args:
		cross: The sums of each shell the first result adds to, of shape
			`(..., n // 2 + 1)`. Of float32 or float64, the type of the
			results.
		power: The sums of each shell the second result adds to, of the
			shape of `cross`.
		images: The half spectra of the images, of shape
			`(..., n, n // 2 + 1)`. Of the complex type of `cross`.
		volumes: The half spectra of the volumes, of shape
			`(..., N, N, N // 2 + 1)`.
		transforms: The 3x4 transforms from a volume to its projection, of
			shape `(..., 3, 4)`.
		shifts: The translations `(x, y)` added to those of the transforms,
			in pixels, of shape `(..., 2)`.
		weights: The weight of each hypothesis, of shape `(...)`.
		radial_weights: The weight of each frequency shell, of shape
			`(..., n // 2 + 1)`. The shells after the last one that does
			not weigh 0 are not read.
		window: The window weighing the voxels around a sample.
		context: The execution context. Defaults to the active one.
		cross_out: An array to write the first result into.
		power_out: An array to write the second result into.
		weight_precision: `"exact"`, or `"coarse"` to let the linear
			window weigh each voxel within `2 ** -6` of its weight where
			the backend has a faster way to, as in `extract_slices`; the
			results may then differ between backends and devices. Every
			other window is exact.

	Returns:
		`cross` and `power` plus the sums of the hypotheses.
	"""
	return _raw.correlate_slices(
		cross,
		power,
		images,
		volumes,
		transforms,
		shifts,
		weights,
		radial_weights,
		window,
		_resolve_precision(weight_precision),
		_resolve_context(context),
		cross_out,
		power_out
	)

def correlate_weighted_slices(  # noqa: PLR0913, PLR0917
	cross: Array,
	power: Array,
	images: Array,
	volumes: Array,
	transforms: Array,
	shifts: Array,
	spectrum_weights: Array,
	weights: Array,
	radial_weights: Array,
	window: GriddingWindow,
	context: ExecutionContext | None = None,
	cross_out: Array | None = None,
	power_out: Array | None = None,
	*,
	weight_precision: str | WeightPrecision = "exact"
) -> tuple[Array, Array]:
	"""Correlate images with slices of volumes weighted per frequency.

	As `correlate_ctf_slices` with a real image in place of the CTF: the
	projection `P` of a hypothesis is the slice of the volume times its
	spectrum weights. Under weights of 1, `2 cross - power` added over the
	shells is what `match_weighted_slices_likelihood` adds to a prior.

	The sums along a batch axis that `cross` and `power` lack, or hold with
	one element, are added up. A hypothesis whose weight is 0 adds nothing
	and its arguments are not read. Pass `cross` and `power` as `cross_out`
	and `power_out` to update them in place.

	Args:
		cross: The sums of each shell the first result adds to, of shape
			`(..., n // 2 + 1)`. Of float32 or float64, the type of the
			results.
		power: The sums of each shell the second result adds to, of the
			shape of `cross`.
		images: The half spectra of the images, of shape
			`(..., n, n // 2 + 1)`. Of the complex type of `cross`.
		volumes: The half spectra of the volumes, of shape
			`(..., N, N, N // 2 + 1)`.
		transforms: The 3x4 transforms from a volume to its projection, of
			shape `(..., 3, 4)`.
		shifts: The translations `(x, y)` added to those of the transforms,
			in pixels, of shape `(..., 2)`.
		spectrum_weights: The real weight of each frequency of the slices,
			of shape `(..., n, n // 2 + 1)`. The shells after the last one
			that does not weigh 0 in `radial_weights` are not read.
		weights: The weight of each hypothesis, of shape `(...)`.
		radial_weights: The weight of each frequency shell, of shape
			`(..., n // 2 + 1)`. The shells after the last one that does
			not weigh 0 are not read.
		window: The window weighing the voxels around a sample.
		context: The execution context. Defaults to the active one.
		cross_out: An array to write the first result into.
		power_out: An array to write the second result into.
		weight_precision: `"exact"`, or `"coarse"` to let the linear
			window weigh each voxel within `2 ** -6` of its weight where
			the backend has a faster way to, as in `extract_slices`; the
			results may then differ between backends and devices. Every
			other window is exact.

	Returns:
		`cross` and `power` plus the sums of the hypotheses.
	"""
	return _raw.correlate_weighted_slices(
		cross,
		power,
		images,
		volumes,
		transforms,
		shifts,
		spectrum_weights,
		weights,
		radial_weights,
		window,
		_resolve_precision(weight_precision),
		_resolve_context(context),
		cross_out,
		power_out
	)

def match_ctf_slices_likelihood(  # noqa: PLR0913, PLR0917
	log_prior: Array,
	images: Array,
	volumes: Array,
	transforms: Array,
	shifts: Array,
	ctf: Array,
	radial_weights: Array,
	window: GriddingWindow,
	optics: CtfOptics,
	pixel_size: float,
	context: ExecutionContext | None = None,
	out: Array | None = None,
	*,
	weight_precision: str | WeightPrecision = "exact"
) -> Array:
	"""Score images against the slices of volumes, seen through their CTF.

	An image, a volume, a transform, a shift and the parameters of a CTF
	make a hypothesis: the image is the projection of the volume that the
	transform and the shift give, seen through the CTF. Every combination
	of the batch elements of the arguments is a hypothesis, and its score
	is added to its prior. The score grows as the image and the projection
	agree.

	With `S` the slice `extract_slices` gives for the transform with
	`shift` added to its translation and radial weights of 1, `c` the CTF
	`ctf_2d` gives, `X` the image, `r` the radial weight of the shell of a
	frequency and `P = c S`, the score is the sum over the half spectrum of
	`m r (2 Re(conj(P) X) - |P|^2)`. `m` is 1 where the x frequency is 0
	and 2 elsewhere, so the sum covers the full spectrum. It is
	`-sum(m r |P - X|^2)` without the term `sum(m r |X|^2)`, which no
	hypothesis changes. See the documentation of
	`match_ctf_slices_likelihood_operation` for the whole contract.

	The scores along a batch axis that `log_prior` lacks, or holds with one
	element, are summed. A hypothesis whose prior is `-inf` is not scored
	and stays `-inf`. Pass `log_prior` as `out` to update it in place.

	Args:
		log_prior: The prior of each hypothesis, of shape `(...)`. Of
			float32 or float64, the type of the result.
		images: The half spectra of the images, of shape
			`(..., n, n // 2 + 1)`. Of the complex type of `log_prior`.
		volumes: The half spectra of the volumes, of shape
			`(..., N, N, N // 2 + 1)`.
		transforms: The 3x4 transforms from a volume to its projection, of
			shape `(..., 3, 4)`.
		shifts: The translations `(x, y)` added to those of the transforms,
			in pixels, of shape `(..., 2)`. Keep the shifts to search here
			and not in `transforms`: a slice is then extracted once for all
			of them.
		ctf: The defocus along and across the astigmatism, in angstroms,
			the angle of the astigmatism from the x axis and the phase
			shift, in radians, of shape `(..., 4)`.
		radial_weights: The weight of each frequency shell, of shape
			`(..., n // 2 + 1)`. A shell that weighs 0 adds nothing.
		window: The window weighing the voxels around a sample.
		optics: The optics of the microscope.
		pixel_size: The size of a pixel of the images, in angstroms.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.
		weight_precision: `"exact"`, or `"coarse"` to let the linear
			window weigh each voxel within `2 ** -6` of its weight where
			the backend has a faster way to, as in `extract_slices`; the
			scores may then differ between backends and devices. Every
			other window is exact.

	Returns:
		The prior plus the scores, of the shape of `log_prior`.
	"""
	precision = _resolve_precision(weight_precision)
	return _raw.match_ctf_slices_likelihood(
		log_prior,
		images,
		volumes,
		transforms,
		shifts,
		ctf,
		radial_weights,
		window,
		optics,
		pixel_size,
		precision,
		_resolve_context(context),
		out
	)

def match_slices_likelihood(  # noqa: PLR0913, PLR0917
	log_prior: Array,
	images: Array,
	volumes: Array,
	transforms: Array,
	shifts: Array,
	radial_weights: Array,
	window: GriddingWindow,
	context: ExecutionContext | None = None,
	out: Array | None = None,
	*,
	weight_precision: str | WeightPrecision = "exact"
) -> Array:
	"""Score images against the slices of volumes as they are.

	As `match_ctf_slices_likelihood` without a CTF: an image, a volume, a
	transform and a shift make a hypothesis, and its projection `P` is the
	slice of the volume.

	The scores along a batch axis that `log_prior` lacks, or holds with one
	element, are summed. A hypothesis whose prior is `-inf` is not scored
	and stays `-inf`. Pass `log_prior` as `out` to update it in place.

	Args:
		log_prior: The prior of each hypothesis, of shape `(...)`. Of
			float32 or float64, the type of the result.
		images: The half spectra of the images, of shape
			`(..., n, n // 2 + 1)`. Of the complex type of `log_prior`.
		volumes: The half spectra of the volumes, of shape
			`(..., N, N, N // 2 + 1)`.
		transforms: The 3x4 transforms from a volume to its projection, of
			shape `(..., 3, 4)`.
		shifts: The translations `(x, y)` added to those of the transforms,
			in pixels, of shape `(..., 2)`. Keep the shifts to search here
			and not in `transforms`: a slice is then extracted once for all
			of them.
		radial_weights: The weight of each frequency shell, of shape
			`(..., n // 2 + 1)`. A shell that weighs 0 adds nothing.
		window: The window weighing the voxels around a sample.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.
		weight_precision: `"exact"`, or `"coarse"` to let the linear
			window weigh each voxel within `2 ** -6` of its weight where
			the backend has a faster way to, as in `extract_slices`; the
			scores may then differ between backends and devices. Every
			other window is exact.

	Returns:
		The prior plus the scores, of the shape of `log_prior`.
	"""
	return _raw.match_slices_likelihood(
		log_prior,
		images,
		volumes,
		transforms,
		shifts,
		radial_weights,
		window,
		_resolve_precision(weight_precision),
		_resolve_context(context),
		out
	)

def match_weighted_slices_likelihood(  # noqa: PLR0913, PLR0917
	log_prior: Array,
	images: Array,
	volumes: Array,
	transforms: Array,
	shifts: Array,
	spectrum_weights: Array,
	radial_weights: Array,
	window: GriddingWindow,
	context: ExecutionContext | None = None,
	out: Array | None = None,
	*,
	weight_precision: str | WeightPrecision = "exact"
) -> Array:
	"""Score images against slices of volumes weighted per frequency.

	As `match_ctf_slices_likelihood` with a real image in place of the CTF:
	the projection `P` of a hypothesis is the slice of the volume times its
	spectrum weights. They take a CTF that `ctf_2d` does not give, such as
	that of a dose-weighted tilt or one with other aberrations. The images
	are not multiplied by them.

	The scores along a batch axis that `log_prior` lacks, or holds with one
	element, are summed. A hypothesis whose prior is `-inf` is not scored
	and stays `-inf`. Pass `log_prior` as `out` to update it in place.

	Args:
		log_prior: The prior of each hypothesis, of shape `(...)`. Of
			float32 or float64, the type of the result.
		images: The half spectra of the images, of shape
			`(..., n, n // 2 + 1)`. Of the complex type of `log_prior`.
		volumes: The half spectra of the volumes, of shape
			`(..., N, N, N // 2 + 1)`.
		transforms: The 3x4 transforms from a volume to its projection, of
			shape `(..., 3, 4)`.
		shifts: The translations `(x, y)` added to those of the transforms,
			in pixels, of shape `(..., 2)`. Keep the shifts to search here
			and not in `transforms`: a slice is then extracted once for all
			of them.
		spectrum_weights: The real weight of each frequency of the slices,
			of shape `(..., n, n // 2 + 1)`. The shells after the last one
			that does not weigh 0 in `radial_weights` are not read.
		radial_weights: The weight of each frequency shell, of shape
			`(..., n // 2 + 1)`. A shell that weighs 0 adds nothing.
		window: The window weighing the voxels around a sample.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.
		weight_precision: `"exact"`, or `"coarse"` to let the linear
			window weigh each voxel within `2 ** -6` of its weight where
			the backend has a faster way to, as in `extract_slices`; the
			scores may then differ between backends and devices. Every
			other window is exact.

	Returns:
		The prior plus the scores, of the shape of `log_prior`.
	"""
	return _raw.match_weighted_slices_likelihood(
		log_prior,
		images,
		volumes,
		transforms,
		shifts,
		spectrum_weights,
		radial_weights,
		window,
		_resolve_precision(weight_precision),
		_resolve_context(context),
		out
	)

# -- optics ---------------------------------------------------------------

def ctf_1d(
	parameters: Array,
	extent: int,
	optics: CtfOptics,
	pixel_size: float,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Evaluate the contrast transfer function of 1D signals.

	The CTF is that of `ctf_2d` without astigmatism, along the x axis.

	Args:
		parameters: The defocus, in angstroms, and the phase shift, in
			radians, of each signal, of shape `(..., 2)`. Of float32 or
			float64, the type of the result.
		extent: The number of samples `n` of a signal.
		optics: The optics of the microscope.
		pixel_size: The size of a sample, in angstroms.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The CTF, of shape `(..., n // 2 + 1)`: the half spectrum of a
		signal, as `rfft` lays it out.
	"""
	return _raw.ctf_1d(
		parameters,
		extent,
		optics,
		pixel_size,
		_resolve_context(context),
		out
	)

def ctf_2d(
	parameters: Array,
	extent: int,
	optics: CtfOptics,
	pixel_size: float,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Evaluate the contrast transfer function of square images.

	The CTF is the one `insert_ctf_slices` weights by, that of RELION:
	positive at low frequency, with a positive defocus for underfocus.

	Args:
		parameters: The defocus along and across the astigmatism, in
			angstroms, the angle of the astigmatism from the x axis and
			the phase shift, in radians, of shape `(..., 4)`. Of float32
			or float64, the type of the result.
		extent: The number of pixels `n` along each axis of an image.
		optics: The optics of the microscope.
		pixel_size: The size of a pixel, in angstroms.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The CTF, of shape `(..., n, n // 2 + 1)`: the half spectrum of an
		image, as `rfft2` lays it out.
	"""
	return _raw.ctf_2d(
		parameters,
		extent,
		optics,
		pixel_size,
		_resolve_context(context),
		out
	)

# -- preprocessing --------------------------------------------------------

def _resolve_bounds(
	bounds: float | tuple[float, float]
) -> tuple[float, float]:
	if isinstance(bounds, tuple):
		lower, upper = bounds
		return lower, upper
	return -bounds, bounds

def standardize_background(
	value: Array,
	key: Array,
	axes: Sequence[int],
	radius: float,
	bounds: float | tuple[float, float],
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Standardize images against the statistics of their background.

	The background of an image holds its elements farther than `radius`
	from its centre, the element at index n // 2 along each of `axes`.
	Each image has the mean of its finite background subtracted and is
	divided by its standard deviation, both computed again without the
	elements whose standardized value lies outside `bounds`. Elements
	that are not finite, or that end up outside the bounds, are replaced
	by standard normal draws keyed by `key`. Pass `value` as `out` to
	standardize it in place.

	Args:
		value: The images, of a floating point type.
		key: The uint64 keys of the draws. It has no image axes and
			broadcasts against the other axes of `value`. A key gives one
			stream of draws over every image it covers, so images sharing
			a key draw different values, and an image with a key of its
			own draws the same values however it is batched.
		axes: The axes of an image. Negative values count from the end.
		radius: The radius of the region left out of the background, in
			elements.
		bounds: The lowest and the highest standardized value kept, on
			either side of 0, or one value `k` for the bounds `(-k, k)`.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The standardized images.
	"""
	return _raw.standardize_background(
		value,
		key,
		list(axes),
		radius,
		*_resolve_bounds(bounds),
		_resolve_context(context),
		out
	)

def standardize_background_2d(
	value: Array,
	key: Array,
	radius: float,
	bounds: float | tuple[float, float],
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Standardize images held in the last two axes.

	As `standardize_background`, with the last two axes as the axes of an
	image.

	Args:
		value: The images, of a floating point type.
		key: The uint64 keys of the draws, one for every image or one
			per image.
		radius: The radius of the region left out of the background, in
			elements.
		bounds: The lowest and the highest standardized value kept, on
			either side of 0, or one value `k` for the bounds `(-k, k)`.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The standardized images.
	"""
	return _raw.standardize_background_2d(
		value,
		key,
		radius,
		*_resolve_bounds(bounds),
		_resolve_context(context),
		out
	)

def standardize_background_3d(
	value: Array,
	key: Array,
	radius: float,
	bounds: float | tuple[float, float],
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Standardize volumes held in the last three axes.

	As `standardize_background`, with the last three axes as the axes of
	a volume.

	Args:
		value: The volumes, of a floating point type.
		key: The uint64 keys of the draws, one for every volume or one
			per volume.
		radius: The radius of the region left out of the background, in
			elements.
		bounds: The lowest and the highest standardized value kept, on
			either side of 0, or one value `k` for the bounds `(-k, k)`.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The standardized volumes.
	"""
	return _raw.standardize_background_3d(
		value,
		key,
		radius,
		*_resolve_bounds(bounds),
		_resolve_context(context),
		out
	)

# -- projection -----------------------------------------------------------

def extract_slices(  # noqa: PLR0913
	volume: Array,
	transforms: Array,
	radial_weights: Array,
	extent: int,
	window: GriddingWindow,
	context: ExecutionContext | None = None,
	out: Array | None = None,
	*,
	weight_precision: str | WeightPrecision = "exact"
) -> Array:
	"""Extract the spectra of projections from the spectrum of a volume.

	Each slice is the half spectrum of a projection of the volume, as
	`rfft2` gives it. It is read from the half spectrum of the volume, as
	`rfftn` gives it, around a central plane, with the weights of `window`,
	and weighted by its radial weight. A volume larger than the slices is
	read as a padded volume. The elements at the frequencies
	`insert_slices` does not insert are 0.

	The transform `[A | t]` of a slice maps the point `p` of the volume,
	`(x, y, z)` in voxels from its centre, to the point `A p + t`, whose
	first two coordinates are the `(x, y)` of the image in pixels from its
	centre. The centre of an extent `m` is the index `m // 2`. The
	operation is the adjoint of `insert_slices`. See the documentation of
	`extract_slices_operation` for the whole contract.

	Args:
		volume: The half spectra of the volumes, of shape
			`(..., N, N, N // 2 + 1)`. Of complex64 or complex128, the type
			of the result.
		transforms: The 3x4 transforms, of shape `(..., 3, 4)`. Of the real
			type of `volume`.
		radial_weights: The weight of each frequency shell, of shape
			`(..., n // 2 + 1)`. A frequency whose shell weighs 0 is 0 in
			the slice.
		extent: The number of pixels `n` along each axis of a slice.
		window: The window weighing the voxels around a sample.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.
		weight_precision: `"exact"`, or `"coarse"` to let the linear
			window weigh each voxel within `2 ** -6` of its weight where
			the backend has a faster way to; the result may then differ
			between backends and devices. Every other window is exact.

	Returns:
		The half spectra of the projections, of shape
		`(..., n, n // 2 + 1)` after the batch axes of the arguments
		broadcast.
	"""
	precision = _resolve_precision(weight_precision)
	return _raw.extract_slices(
		volume,
		transforms,
		radial_weights,
		extent,
		window,
		precision,
		_resolve_context(context),
		out
	)

# -- reconstruction -------------------------------------------------------

def _resolve_shifts(
	shifts: Array | None, like: Array, context: ExecutionContext
) -> Array:
	if shifts is not None:
		return shifts
	return zeros([2], like.data_type, context=context)

def _resolve_weights(
	weights: Array | None, like: Array, context: ExecutionContext
) -> Array:
	if weights is not None:
		return weights
	return ones([], like.data_type, context=context)

def insert_slices(  # noqa: PLR0913, PLR0917
	numerator: Array,
	denominator: Array,
	slices: Array,
	transforms: Array,
	radial_weights: Array,
	window: GriddingWindow,
	shifts: Array | None = None,
	weights: Array | None = None,
	context: ExecutionContext | None = None,
	numerator_out: Array | None = None,
	denominator_out: Array | None = None
) -> tuple[Array, Array]:
	"""Insert the spectra of projections into the spectrum of a volume.

	Each slice is the half spectrum of a projection of a volume, as `rfft2`
	gives it. It is added to a numerator, weighted by its radial weight and
	spread over the voxels by `window`, and its weight is added to a
	denominator. The numerator divided by the denominator estimates the half
	spectrum of the volume, which `irfft3` takes back to the volume. Pass
	the accumulators as `numerator_out` and `denominator_out` to update them
	in place.

	The transform `[A | t]` of a slice maps the point `p` of the volume,
	`(x, y, z)` in voxels from its centre, to the point `A p + t`, whose
	first two coordinates are the `(x, y)` of the image in pixels from its
	centre. The centre of an extent `m` is the index `m // 2`. The shift of
	a slice is added to the first two elements of `t`. See the
	documentation of `insert_slices_operation` for the whole contract.

	The batch axes of the inputs broadcast, so images `(I, 1, 1, n, h)`,
	transforms `(R, 1, 3, 4)`, shifts `(T, 2)` and weights `(I, R, T)`
	insert every image at every transform and shift, each under its weight.
	The slices that share a transform are summed before they are inserted.

	Args:
		numerator: The complex accumulator, of shape `(..., N, N, N // 2 + 1)`.
		denominator: The real accumulator, of the same shape.
		slices: The half spectra of the projections, of shape
			`(..., n, n // 2 + 1)`.
		transforms: The 3x4 transforms, of shape `(..., 3, 4)`.
		radial_weights: The weight of each frequency shell, of shape
			`(..., n // 2 + 1)`. A frequency whose shell weighs 0 is not
			inserted.
		window: The window spreading a sample over the voxels.
		shifts: The `(x, y)` shifts of the slices, in pixels, of shape
			`(..., 2)`. Defaults to no shift.
		weights: The weight of each slice, of shape `(...)`. A slice whose
			weight is 0 adds nothing and is not read. Defaults to 1.
		context: The execution context. Defaults to the active one.
		numerator_out: An array to write the numerator into.
		denominator_out: An array to write the denominator into.

	Returns:
		The numerator and the denominator.
	"""
	context = _resolve_context(context)
	return _raw.insert_slices(
		numerator,
		denominator,
		slices,
		transforms,
		_resolve_shifts(shifts, denominator, context),
		_resolve_weights(weights, denominator, context),
		radial_weights,
		window,
		context,
		numerator_out,
		denominator_out
	)

def insert_weighted_slices(  # noqa: PLR0913, PLR0917
	numerator: Array,
	denominator: Array,
	slices: Array,
	spectrum_weights: Array,
	transforms: Array,
	radial_weights: Array,
	window: GriddingWindow,
	shifts: Array | None = None,
	weights: Array | None = None,
	context: ExecutionContext | None = None,
	numerator_out: Array | None = None,
	denominator_out: Array | None = None
) -> tuple[Array, Array]:
	"""Insert slices with a denominator weight per frequency.

	As `insert_slices`, with the denominator receiving the spectrum weight
	of each frequency of a slice rather than 1. A weight the numerator needs
	is multiplied into the slices beforehand.

	Args:
		numerator: The complex accumulator, of shape `(..., N, N, N // 2 + 1)`.
		denominator: The real accumulator, of the same shape.
		slices: The half spectra of the projections, of shape
			`(..., n, n // 2 + 1)`.
		spectrum_weights: The real weight of each frequency of the slices,
			of shape `(..., n, n // 2 + 1)`.
		transforms: The 3x4 transforms, of shape `(..., 3, 4)`.
		radial_weights: The weight of each frequency shell, of shape
			`(..., n // 2 + 1)`.
		window: The window spreading a sample over the voxels.
		shifts: The `(x, y)` shifts of the slices, in pixels, of shape
			`(..., 2)`. Defaults to no shift.
		weights: The weight of each slice, of shape `(...)`. A slice whose
			weight is 0 adds nothing and is not read. Defaults to 1.
		context: The execution context. Defaults to the active one.
		numerator_out: An array to write the numerator into.
		denominator_out: An array to write the denominator into.

	Returns:
		The numerator and the denominator.
	"""
	context = _resolve_context(context)
	return _raw.insert_weighted_slices(
		numerator,
		denominator,
		slices,
		spectrum_weights,
		transforms,
		_resolve_shifts(shifts, denominator, context),
		_resolve_weights(weights, denominator, context),
		radial_weights,
		window,
		context,
		numerator_out,
		denominator_out
	)

def insert_ctf_slices(  # noqa: PLR0913, PLR0917
	numerator: Array,
	denominator: Array,
	slices: Array,
	transforms: Array,
	ctf: Array,
	radial_weights: Array,
	window: GriddingWindow,
	optics: CtfOptics,
	pixel_size: float,
	shifts: Array | None = None,
	weights: Array | None = None,
	context: ExecutionContext | None = None,
	numerator_out: Array | None = None,
	denominator_out: Array | None = None
) -> tuple[Array, Array]:
	"""Insert slices weighted by their contrast transfer function.

	As `insert_slices`, with the numerator receiving the CTF `c(k)` times
	the slice and the denominator `c(k)^2`. The CTF is that of RELION:
	positive at low frequency, with a positive defocus for underfocus.

	Args:
		numerator: The complex accumulator, of shape `(..., N, N, N // 2 + 1)`.
		denominator: The real accumulator, of the same shape.
		slices: The half spectra of the projections, of shape
			`(..., n, n // 2 + 1)`.
		transforms: The 3x4 transforms, of shape `(..., 3, 4)`.
		ctf: The defocus along and across the astigmatism, in angstroms,
			the angle of the astigmatism from the x axis and the phase
			shift, in radians, of shape `(..., 4)`.
		radial_weights: The weight of each frequency shell, of shape
			`(..., n // 2 + 1)`.
		window: The window spreading a sample over the voxels.
		optics: The optics of the microscope.
		pixel_size: The size of a pixel of the images, in angstroms.
		shifts: The `(x, y)` shifts of the slices, in pixels, of shape
			`(..., 2)`. Defaults to no shift.
		weights: The weight of each slice, of shape `(...)`. A slice whose
			weight is 0 adds nothing and is not read. Defaults to 1.
		context: The execution context. Defaults to the active one.
		numerator_out: An array to write the numerator into.
		denominator_out: An array to write the denominator into.

	Returns:
		The numerator and the denominator.
	"""
	context = _resolve_context(context)
	return _raw.insert_ctf_slices(
		numerator,
		denominator,
		slices,
		transforms,
		_resolve_shifts(shifts, denominator, context),
		ctf,
		_resolve_weights(weights, denominator, context),
		radial_weights,
		window,
		optics,
		pixel_size,
		context,
		numerator_out,
		denominator_out
	)

def correct_gridding_3d(
	volume: Array,
	window: GriddingWindow,
	grid_extent: int,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Divide volumes by the Fourier transform of a gridding window.

	The origin of each axis of extent `m` lies at `m // 2`. The element at
	`(i, j, k)` is divided by `F(u(i)) F(u(j)) F(u(k))`, where `u(i)` is
	`(i - m // 2) / grid_extent`, in cycles per voxel of the grid, and `F`
	is the Fourier transform of the profile of the window, 1 at 0. Where
	`F` is 0, the result is infinite or not a number.

	Args:
		volume: The volumes, of shape `(..., n_z, n_y, n_x)`. Of float32 or
			float64, the type of the result.
		window: The gridding window.
		grid_extent: The extent of the grid the frequencies are measured
			on, in voxels.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The corrected volumes, of the shape of `volume`.
	"""
	return _raw.correct_gridding_3d(
		volume,
		window,
		grid_extent,
		_resolve_context(context),
		out
	)

# -- spectrum -------------------------------------------------------------

def half_spectrum_radial_average_2d(
	spectrum: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Average the half spectrum of square images over its shells.

	The shell of a frequency is its magnitude rounded to the nearest
	integer, the frequencies being those of `numpy.fft.fftfreq` and
	`numpy.fft.rfftfreq` times `n`. The mean is over the full spectrum the
	half stands for, so an element whose frequency along the last axis is
	neither 0 nor `n / 2` counts twice.

	Args:
		spectrum: The half spectra, of shape `(..., n, n // 2 + 1)`, as
			`rfft2` lays them out. Of float32 or float64, the type of the
			result.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The mean of each shell, of shape `(..., n // 2 + 1)`.
	"""
	return _raw.half_spectrum_radial_average_2d(
		spectrum,
		_resolve_context(context),
		out
	)

def half_spectrum_radial_average_3d(
	spectrum: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Average the half spectrum of cubic volumes over its shells.

	As `half_spectrum_radial_average_2d`, for volumes.

	Args:
		spectrum: The half spectra, of shape `(..., n, n, n // 2 + 1)`, as
			`rfftn` lays them out. Of float32 or float64, the type of the
			result.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The mean of each shell, of shape `(..., n // 2 + 1)`.
	"""
	return _raw.half_spectrum_radial_average_3d(
		spectrum,
		_resolve_context(context),
		out
	)

def half_spectrum_radial_count_2d(
	extent: int,
	data_type: NumericalType,
	*,
	affinity: MemoryResourceAffinity = MemoryResourceAffinity.device,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Count the frequencies of a square image's spectrum in each shell.

	The shells and the count are those of `half_spectrum_radial_average_2d`
	and cover the full spectrum: the mean of a shell times its count is the
	sum over the shell.

	With an even `n` the last shell counts the frequencies whose x or y
	component is `n / 2` or `-n / 2`, which the sums of
	`correlate_ctf_slices` leave out. The sums of its other shells, and of
	every shell with an odd `n`, are over as many frequencies as the count.


	Args:
		extent: The number of pixels `n` along each axis of the image.
		data_type: Element type of the result, float32 or float64. A count
			it does not represent is rounded to the nearest value.
		affinity: Affinity of the memory resource the array is allocated
			in. Defaults to the device's, which is host memory when the
			device is the CPU.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The number of frequencies of each shell, of shape
		`(n // 2 + 1,)`.
	"""
	return _raw.half_spectrum_radial_count_2d(
		extent,
		data_type,
		affinity,
		_resolve_context(context),
		out
	)

def half_spectrum_radial_count_3d(
	extent: int,
	data_type: NumericalType,
	*,
	affinity: MemoryResourceAffinity = MemoryResourceAffinity.device,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Count the frequencies of a cubic volume's spectrum in each shell.

	As `half_spectrum_radial_count_2d`, for volumes and the shells of
	`half_spectrum_radial_average_3d`.


	Args:
		extent: The number of voxels `n` along each axis of the volume.
		data_type: Element type of the result, float32 or float64. A count
			it does not represent is rounded to the nearest value: float32
			holds every count up to `2 ** 24`, which a volume exceeds only
			past 2300 voxels along each axis.
		affinity: Affinity of the memory resource the array is allocated
			in. Defaults to the device's, which is host memory when the
			device is the CPU.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The number of frequencies of each shell, of shape
		`(n // 2 + 1,)`.
	"""
	return _raw.half_spectrum_radial_count_3d(
		extent,
		data_type,
		affinity,
		_resolve_context(context),
		out
	)

def half_spectrum_radial_power_2d(
	spectrum: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Average the power of the half spectrum of square images over its shells.

	The power of an element is its squared modulus. The result is
	`half_spectrum_radial_average_2d(abs2(spectrum))`, with its shells and
	its count of the frequencies, but the squared moduli are computed in
	double precision and never rounded to float32: those beyond its range,
	or below it, count for what they are.

	Args:
		spectrum: The half spectra, of shape `(..., n, n // 2 + 1)`, as
			`rfft2` lays them out. Of complex64 or complex128.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The mean power of each shell, of shape `(..., n // 2 + 1)` and of
		the real type of `spectrum`.
	"""
	return _raw.half_spectrum_radial_power_2d(
		spectrum,
		_resolve_context(context),
		out
	)

def half_spectrum_radial_power_3d(
	spectrum: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Average the power of the half spectrum of cubic volumes over its shells.

	As `half_spectrum_radial_power_2d`, for volumes.

	Args:
		spectrum: The half spectra, of shape `(..., n, n, n // 2 + 1)`, as
			`rfftn` lays them out. Of complex64 or complex128.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The mean power of each shell, of shape `(..., n // 2 + 1)` and of
		the real type of `spectrum`.
	"""
	return _raw.half_spectrum_radial_power_3d(
		spectrum,
		_resolve_context(context),
		out
	)

def half_spectrum_radial_cross_power_2d(
	a: Array, b: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Average the cross power of the half spectra of square images over shells.

	The cross power of two elements is the real part of the product of the
	conjugate of the first and the second. The result is its mean over each
	shell of the full spectrum, with the shells and the count of the
	frequencies of `half_spectrum_radial_average_2d`. The products are
	computed and added in double precision.

	`half_spectrum_radial_cross_power_2d(x, x)` is
	`half_spectrum_radial_power_2d(x)`. The cross power over the power of `a`
	is the scale of each shell of `a` that fits `b` best.

	Args:
		a: The first half spectra, of shape `(..., n, n // 2 + 1)`, as
			`rfft2` lays them out. Of complex64 or complex128.
		b: The second half spectra, of the same extent and type. The batch
			axes of `a` and `b` broadcast.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The mean cross power of each shell, of shape `(..., n // 2 + 1)`
		and of the real type of `a`.
	"""
	return _raw.half_spectrum_radial_cross_power_2d(
		a, b,
		_resolve_context(context),
		out
	)

def half_spectrum_radial_cross_power_3d(
	a: Array, b: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Average the cross power of the half spectra of cubic volumes over shells.

	As `half_spectrum_radial_cross_power_2d`, for volumes.

	Args:
		a: The first half spectra, of shape `(..., n, n, n // 2 + 1)`, as
			`rfftn` lays them out. Of complex64 or complex128.
		b: The second half spectra, of the same extent and type. The batch
			axes of `a` and `b` broadcast.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The mean cross power of each shell, of shape `(..., n // 2 + 1)`
		and of the real type of `a`.
	"""
	return _raw.half_spectrum_radial_cross_power_3d(
		a, b,
		_resolve_context(context),
		out
	)

def half_spectrum_radial_correlation_2d(
	a: Array, b: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Correlate the half spectra of square images over each of their shells.

	The Fourier ring correlation: the cross power of a shell over the square
	root of the product of the powers of the shell in `a` and in `b`, as
	`half_spectrum_radial_cross_power_2d` and `half_spectrum_radial_power_2d`
	define them. It is computed in double precision and lies between -1 and
	1.

	It is 0 where either power is 0, whatever the other spectrum holds. In
	any other shell a value that is not finite, or a power beyond the range
	of float64, gives NaN.

	Args:
		a: The first half spectra, of shape `(..., n, n // 2 + 1)`, as
			`rfft2` lays them out. Of complex64 or complex128.
		b: The second half spectra, of the same extent and type. The batch
			axes of `a` and `b` broadcast.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The correlation of each shell, of shape `(..., n // 2 + 1)`
		and of the real type of `a`.
	"""
	return _raw.half_spectrum_radial_correlation_2d(
		a, b,
		_resolve_context(context),
		out
	)

def half_spectrum_radial_correlation_3d(
	a: Array, b: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Correlate the half spectra of cubic volumes over each of their shells.

	The Fourier shell correlation. As `half_spectrum_radial_correlation_2d`,
	for volumes.

	Args:
		a: The first half spectra, of shape `(..., n, n, n // 2 + 1)`, as
			`rfftn` lays them out. Of complex64 or complex128.
		b: The second half spectra, of the same extent and type. The batch
			axes of `a` and `b` broadcast.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The correlation of each shell, of shape `(..., n // 2 + 1)`
		and of the real type of `a`.
	"""
	return _raw.half_spectrum_radial_correlation_3d(
		a, b,
		_resolve_context(context),
		out
	)

def radial_half_spectrum_2d(
	profile: Array,
	extent: int,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Spread a value per shell over the half spectrum of square images.

	Every element takes the value of the shell of its frequency, the
	shells being those of `half_spectrum_radial_average_2d`, and 0 beyond
	the last shell.

	Args:
		profile: The value of each shell, of shape `(..., n // 2 + 1)`. Of
			float32 or float64, the type of the result.
		extent: The number of pixels `n` along each axis of an image.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The half spectra, of shape `(..., n, n // 2 + 1)`.
	"""
	return _raw.radial_half_spectrum_2d(
		profile,
		extent,
		_resolve_context(context),
		out
	)

def radial_half_spectrum_3d(
	profile: Array,
	extent: int,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Spread a value per shell over the half spectrum of cubic volumes.

	As `radial_half_spectrum_2d`, for volumes.

	Args:
		profile: The value of each shell, of shape `(..., n // 2 + 1)`. Of
			float32 or float64, the type of the result.
		extent: The number of voxels `n` along each axis of a volume.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The half spectra, of shape `(..., n, n, n // 2 + 1)`.
	"""
	return _raw.radial_half_spectrum_3d(
		profile,
		extent,
		_resolve_context(context),
		out
	)

def resize_half_spectrum_2d(
	spectrum: Array,
	extent: int,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Sample the half spectra of square images on another extent.

	Every element of the result is the element of `spectrum` at its
	frequency `(k_y, k_x)`, and 0 when `spectrum` does not hold that
	frequency, the frequencies being those of `numpy.fft.fftfreq` and
	`numpy.fft.rfftfreq` times the extent. So a smaller extent drops the
	high frequencies, a larger one pads with zeros, and the same one
	copies.

	The elements are not scaled. When the image holds only frequencies
	that both extents hold, the result times `(extent / n) ** 2` is the
	half spectrum of the image sampled on `extent` by `extent` pixels.

	For an even extent the row at half of it holds the negative frequency
	alone. That row is copied as any other: the row of the opposite
	frequency is neither added to it nor filled from it.

	Args:
		spectrum: The half spectra, of shape `(..., n, n // 2 + 1)`, as
			`rfft2` lays them out. Of a complex type, the type of the
			result.
		extent: The number of pixels `m` along each axis of a resized
			image.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The resized half spectra, of shape `(..., m, m // 2 + 1)`.
	"""
	return _raw.resize_half_spectrum_2d(
		spectrum,
		extent,
		_resolve_context(context),
		out
	)

def resize_half_spectrum_3d(
	spectrum: Array,
	extent: int,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Sample the half spectra of cubic volumes on another extent.

	As `resize_half_spectrum_2d`, for volumes: the planes follow the rule
	of the rows. When the volume holds only frequencies that both extents
	hold, the result times `(extent / n) ** 3` is the half spectrum of the
	volume sampled on `extent` voxels along each axis.

	Args:
		spectrum: The half spectra, of shape `(..., n, n, n // 2 + 1)`, as
			`rfft3` lays them out. Of a complex type, the type of the
			result.
		extent: The number of voxels `m` along each axis of a resized
			volume.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The resized half spectra, of shape `(..., m, m, m // 2 + 1)`.
	"""
	return _raw.resize_half_spectrum_3d(
		spectrum,
		extent,
		_resolve_context(context),
		out
	)

def translate_half_spectrum_2d(
	spectrum: Array,
	shift: Array,
	context: ExecutionContext | None = None,
	out: Array | None = None
) -> Array:
	"""Translate square images through their half spectra.

	The element at the frequency `(k_y, k_x)` is multiplied by
	`exp(-2j * pi * (k_x * s_x + k_y * s_y) / n)`, the frequencies being
	those of `numpy.fft.fftfreq` and `numpy.fft.rfftfreq` times `n`. The
	image is periodic, so a shift of whole pixels rolls it: the pixel at
	`[y, x]` moves to `[y + s_y, x + s_x]`.

	Args:
		spectrum: The half spectra, of shape `(..., n, n // 2 + 1)`, as
			`rfft2` lays them out. Of complex64 or complex128, the type
			of the result.
		shift: The translation `(s_x, s_y)` of each image, in pixels, of
			shape `(..., 2)`. Of the real type of `spectrum`.
		context: The execution context. Defaults to the active one.
		out: An array to write the result into.

	Returns:
		The half spectra of the moved images, of shape
		`(..., n, n // 2 + 1)` after the batch axes of both arguments
		broadcast.
	"""
	return _raw.translate_half_spectrum_2d(
		spectrum,
		shift,
		_resolve_context(context),
		out
	)
