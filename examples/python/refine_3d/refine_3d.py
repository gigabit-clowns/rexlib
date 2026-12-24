#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only

"""Refine a map against the particles of a STAR file, as RELION's auto-refine.

A gold-standard 3D refinement with rexlib: the particles are split in two
halves that never see each other's map above a resolution, and iterations
of expectation and maximization follow each other, with a finer search of
the poses whenever the resolution and the poses stop changing, until the
search is finer than what the data can tell apart.

Before every iteration, on the host, from what the last one found:

1. The resolution of the iteration, from the Fourier shell correlation of
	the two half-maps, gives the size the particles are compared at and the
	smaller size of the coarse pass. Everything on the device has those
	sizes: the particles are cropped in Fourier space, and so are the
	references and the sums of the next maps.
2. The orientations and shifts of the search are made as tables: a HEALPix
	grid of viewing directions times the in-plane angles, or, once the grid
	is fine enough, the rotations around the pose a particle already has,
	with a Gaussian prior. The particles of a local search are read in the
	order of their viewing directions, so that a batch reads and writes one
	neighbourhood of the volumes.

For every batch of particles of a half, on the device and nowhere else:

3. The particles are masked, taken to Fourier space with `rexlib.rfft2`,
	cropped with `rexlib.em.resize_half_spectrum_2d` and centred with
	`rexlib.em.translate_half_spectrum_2d`.
4. `rexlib.em.match_ctf_slices` scores every particle at every orientation
	and shift of the coarse pass, on top of the priors.
5. `rexlib.logsumexp`, `rexlib.top_k` and `rexlib.cumulative_sum` keep the
	hypotheses that hold nearly all the posterior probability of each
	particle, and `rexlib.take_along_axis` gathers them.
6. `rexlib.matmul` refines each into 8 orientations, with 4 shifts, which
	`rexlib.em.match_ctf_slices` scores at the size of the iteration and
	`rexlib.softmax` turns into posterior probabilities.
7. `rexlib.em.insert_ctf_slices` adds the particle to the sums of the map
	of its half at each hypothesis, weighted by its probability, and
	`rexlib.em.correlate_ctf_slices` gives what the noise spectrum, the
	scale of each group and the norm of each particle are found from.

After every iteration:

8. The two halves are joined at low resolution, their Fourier shell
	correlation gives the prior of the maps and the resolution, and each
	half-map is the quotient of its sums with that prior, taken to real
	space with `rexlib.irfft3` and masked.

The last iteration compares all the frequencies of the particles and adds
the two halves into one map.

It runs on any device. The particles stream through three stages, each
batch of them under way while the batches before it are in the next stages:
`read_batches` reads them on vitrio's thread pool, `upload` copies them to
the device on a queue of its own, and `align` does steps 3 to 7. The last
two only enqueue work. `complete` draws batches through the stages and
waits for the one `--in-flight` places behind the newest, which is all that
holds the host back.

	python refine_3d.py particles.star reference.mrc Refine3D/run

The STAR file holds an optics and a particles table. Image names are
relative to `--root`, the directory of the STAR file unless given.
"""

from __future__ import annotations

import argparse
import dataclasses
import math
import time
from collections import deque
from collections.abc import Iterable, Iterator
from pathlib import Path

import numpy as np
import pandas as pd
import rexlib
import starfile
import vitrio as vio
import vitrio.data
from tqdm import tqdm

REAL = np.float32
NOISE_PARTICLES = 1000
ACCURACY_PARTICLES = 100
ACCURACY_THRESHOLD = 4.60517
FIRST_PRIOR_SHELL = 5
UNDEFINED_RESOLUTION = 999.0
SCALED_DATA_VS_PRIOR = 3.0
WIDEST_SCALE = 5.0
MASK_EDGE = 5.0
FILTER_EDGE = 2.0
FIRST_SIGMA_OFFSET = 10.0
SMALLEST_SIGMA2_OFFSET = 2.0
FIRST_SHELLS_AHEAD = 10
CONFIDENT_PROBABILITY = 0.1
CORRELATED_AT_LIMIT = 0.2
LOWEST_CORRELATION = 0.001
HIGHEST_CORRELATION = 0.999
LARGEST_PERTURBATION = 0.5
PRIOR_REACH = 3.0
STILL_FRACTION = 0.40
UNMEASURED_CHANGE = 999.0


def parse_arguments() -> argparse.Namespace:
	"""Parse the command line."""
	parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
	parser.add_argument(
		"star", type=Path, help="RELION STAR file of the particles"
	)
	parser.add_argument(
		"reference", type=Path, help="MRC file of the first reference map"
	)
	parser.add_argument(
		"output", type=Path,
		help="prefix of the files written, as 'Refine3D/run'"
	)
	parser.add_argument(
		"-d", "--device", default="cpu",
		help="device computing, as 'cpu' or 'cuda:0' (default: %(default)s)"
	)
	parser.add_argument(
		"-b", "--batch-size", type=int, default=32,
		help="particles aligned per call (default: %(default)s)"
	)
	parser.add_argument(
		"--ini-high", type=float, default=60.0,
		help="resolution the first reference is filtered to, in angstroms "
		"(default: %(default)s)"
	)
	parser.add_argument(
		"--healpix-order", type=int, default=2,
		help="HEALPix order of the first grid of orientations, whose step is "
		"60 degrees over two to the order (default: %(default)s)"
	)
	parser.add_argument(
		"--local-healpix-order", type=int, default=4,
		help="HEALPix order from which the search is around the pose of "
		"each particle (default: %(default)s)"
	)
	parser.add_argument(
		"-s", "--offset-step", type=float, default=2.0,
		help="first step between shifts, in pixels (default: %(default)s)"
	)
	parser.add_argument(
		"-r", "--offset-range", type=float, default=5.0,
		help="first largest shift from the origin of a particle, in pixels "
		"(default: %(default)s)"
	)
	parser.add_argument(
		"-k", "--candidates", type=int, default=128,
		help="hypotheses of the coarse pass refined for each particle, at "
		"most (default: %(default)s)"
	)
	parser.add_argument(
		"-m", "--mass", type=float, default=0.999,
		help="posterior probability the hypotheses kept for a particle hold "
		"(default: %(default)s)"
	)
	parser.add_argument(
		"-t", "--tau2-fudge", type=float, default=1.0,
		help="factor on the signal in the prior of the maps, RELION's T "
		"(default: %(default)s)"
	)
	parser.add_argument(
		"--low-resol-join-halves", type=float, default=40.0,
		help="resolution below which the two halves are joined, in "
		"angstroms, or 0 to keep them apart (default: %(default)s)"
	)
	parser.add_argument(
		"--particle-diameter", type=float, default=None,
		help="diameter of the masks of the particles and of the maps, in "
		"angstroms (default: the box less the edges of the mask)"
	)
	parser.add_argument(
		"--firstiter-cc", action="store_true",
		help="take the best cross-correlation in the first iteration, for a "
		"reference that is not on the scale of the particles"
	)
	parser.add_argument(
		"--max-iterations", type=int, default=999,
		help="iterations run at most (default: %(default)s)"
	)
	parser.add_argument(
		"--pad", type=float, default=2.0,
		help="padding of the volumes over the size the particles are "
		"compared at (default: %(default)s)"
	)
	parser.add_argument(
		"--window", choices=("nearest", "linear", "kaiser-bessel"),
		default="linear",
		help="gridding window (default: %(default)s)"
	)
	parser.add_argument(
		"--seed", type=int, default=None,
		help="seed of the halves and of the perturbations of the search "
		"(default: drawn)"
	)
	parser.add_argument(
		"--limit", type=int, default=None,
		help="only the first particles, for a quick run"
	)
	parser.add_argument(
		"--root", type=Path, default=None,
		help="directory the image names are relative to "
		"(default: that of the STAR file)"
	)
	parser.add_argument(
		"--prefetch", type=int, default=4,
		help="batches read ahead (default: %(default)s)"
	)
	parser.add_argument(
		"--in-flight", type=int, default=1,
		help="batches enqueued ahead of the one the device is done with "
		"(default: %(default)s)"
	)
	parser.add_argument(
		"-j", "--threads", type=int, default=None,
		help="threads computing, for the cpu device (default: one per "
		"hardware thread, or REXLIB_NUM_THREADS)"
	)
	parser.add_argument(
		"--io-threads", type=int, default=8,
		help="threads reading the particles (default: %(default)s)"
	)
	arguments = parser.parse_args()
	if arguments.threads is not None and arguments.device != "cpu":
		parser.error("--threads counts the threads of the cpu device")
	if arguments.in_flight < 1:
		parser.error("--in-flight is at least 1")
	return arguments


# -- STAR file ------------------------------------------------------------

def read_particles(star: Path, limit: int | None):
	"""Read the particles and the optics groups of a RELION STAR file."""
	data = starfile.read(star, always_dict=True)
	particles = data["particles"]
	optics = data["optics"].set_index("rlnOpticsGroup")
	if limit is not None:
		particles = particles.iloc[:limit]
	return particles.reset_index(drop=True), optics


def origin_columns(particles) -> tuple[str, str]:
	"""Name the columns that hold the origins of the particles."""
	if "rlnOriginX" in particles and "rlnOriginXAngst" not in particles:
		return "rlnOriginX", "rlnOriginY"
	return "rlnOriginXAngst", "rlnOriginYAngst"


def make_origins(particles, pixel_size: float) -> np.ndarray:
	"""Gather the origin (x, y) of each particle, in pixels."""
	columns = origin_columns(particles)
	if columns[0] not in particles:
		return np.zeros((len(particles), 2), dtype=REAL)
	unit = pixel_size if columns[0].endswith("Angst") else 1.0
	origins = particles[list(columns)].to_numpy() / unit
	return origins.astype(REAL)


def make_ctf(particles) -> np.ndarray:
	"""Gather the four CTF parameters of rexlib for each particle."""
	phase_shift = (
		particles["rlnPhaseShift"].to_numpy()
		if "rlnPhaseShift" in particles else np.zeros(len(particles))
	)
	return np.stack([
		particles["rlnDefocusU"].to_numpy(),
		particles["rlnDefocusV"].to_numpy(),
		np.radians(particles["rlnDefocusAngle"].to_numpy()),
		np.radians(phase_shift),
	], axis=-1).astype(REAL)


def find_groups(particles) -> Groups:
	"""Group the particles as RELION does.

	By `rlnGroupName`, by micrograph without it, and all together without
	either.
	"""
	for column in ("rlnGroupName", "rlnMicrographName"):
		if column in particles:
			index, names = pd.factorize(particles[column])
			return Groups(
				names=[str(name) for name in names],
				sizes=np.bincount(index),
				index=index,
			)
	return Groups(
		names=["all"],
		sizes=np.array([len(particles)]),
		index=np.zeros(len(particles), dtype=np.int64),
	)


def assign_halves(particles, generator: np.random.Generator) -> np.ndarray:
	"""Tell the half of each particle, 0 or 1.

	From `rlnRandomSubset`, and at random without it.
	"""
	if "rlnRandomSubset" in particles:
		return particles["rlnRandomSubset"].to_numpy().astype(np.int64) - 1
	halves = np.arange(len(particles)) % 2
	generator.shuffle(halves)
	return halves


def read_poses(particles, pixel_size: float) -> Poses:
	"""Gather the poses the particles come with, or the pose of no rotation."""
	count = len(particles)
	angles = [
		particles[column].to_numpy() if column in particles
		else np.zeros(count)
		for column in ("rlnAngleRot", "rlnAngleTilt", "rlnAnglePsi")
	]
	norms = (
		particles["rlnNormCorrection"].to_numpy(dtype=np.float64)
		if "rlnNormCorrection" in particles else np.ones(count)
	)
	return Poses(
		matrices=euler_matrices(*angles).astype(REAL),
		origins=make_origins(particles, pixel_size),
		norms=norms,
		probabilities=np.zeros(count, dtype=REAL),
		significant=np.zeros(count, dtype=np.int64),
	)


def locate_images(
	names, root: Path, size: int
) -> vitrio.data.ImageSource:
	"""Locate the images of the particles, checking that they fit the box.

	A stack may declare its images as volumes of one section, which gives
	each a leading axis of extent 1.
	"""
	images = vitrio.data.ImageSource(
		vitrio.data.parse_locations(names, root=root),
		data_type=np.float32,
	)
	if images.shape not in ((size, size), (1, size, size)):
		raise SystemExit(
			f"the images are of shape {images.shape}, and rlnImageSize "
			f"is {size}"
		)
	return images


def write_particles(
	particles, optics, poses: Poses, halves: np.ndarray, groups: Groups,
	pixel_size: float, output: Path,
) -> None:
	"""Write the particles with what was found for them."""
	rot, tilt, psi = euler_angles(poses.matrices)
	particles = particles.copy()
	particles["rlnAngleRot"] = rot
	particles["rlnAngleTilt"] = tilt
	particles["rlnAnglePsi"] = psi
	columns = origin_columns(particles)
	unit = pixel_size if columns[0].endswith("Angst") else 1.0
	particles[columns[0]] = poses.origins[:, 0] * unit
	particles[columns[1]] = poses.origins[:, 1] * unit
	particles["rlnClassNumber"] = 1
	particles["rlnNormCorrection"] = poses.norms
	particles["rlnRandomSubset"] = halves + 1
	particles["rlnGroupNumber"] = groups.index + 1
	particles["rlnMaxValueProbDistribution"] = poses.probabilities
	particles["rlnNrOfSignificantSamples"] = poses.significant
	starfile.write(
		{"optics": optics.reset_index(), "particles": particles}, output,
		overwrite=True,
	)


def write_model(
	state: State, half: Half | None, imaging: Imaging, groups: Groups,
	fudge: float, output: Path,
) -> None:
	"""Write the model of a half, or of both, in the tables of RELION.

	RELION holds the variance of each of the two components of a frequency
	of a transform divided by the number of pixels, which is the mean
	squared amplitude here over twice the fourth power of the size. Without
	a half the noise spectrum and the scales are the means of the two.
	"""
	size, pixel_size = imaging.size, imaging.pixel_size
	unit = 2 * size**4
	shells = np.arange(size // 2 + 1)
	frequency = shells / (size * pixel_size)
	with np.errstate(divide="ignore"):
		period = np.where(shells > 0, 1 / frequency, UNDEFINED_RESOLUTION)
	halves = state.halves if half is None else [half]
	variance = np.mean([each.variance for each in halves], axis=0)
	scales = np.mean([each.scales for each in halves], axis=0)
	sampling = state.sampling
	general = {
		"rlnReferenceDimensionality": 3,
		"rlnDataDimensionality": 2,
		"rlnOriginalImageSize": size,
		"rlnCurrentResolution": resolution_of(state.shell, imaging),
		"rlnCurrentImageSize": state.sizes.fine,
		"rlnPaddingFactor": state.sizes.volume / state.sizes.fine,
		"rlnPixelSize": pixel_size,
		"rlnNrClasses": 1,
		"rlnNrGroups": len(groups.names),
		"rlnTau2FudgeFactor": fudge,
		"rlnNormCorrectionAverage": state.norm_average,
		"rlnSigmaOffsetsAngst": state.sigma_offset * pixel_size,
		"rlnOrientationalPriorMode": int(sampling.local),
		"rlnSigmaPriorRotAngle": sampling.step if sampling.local else 0.0,
		"rlnSigmaPriorTiltAngle": sampling.step if sampling.local else 0.0,
		"rlnSigmaPriorPsiAngle": sampling.step if sampling.local else 0.0,
		"rlnAveragePmax": state.probability,
	}
	classes = pd.DataFrame({
		"rlnClassDistribution": [1.0],
		"rlnAccuracyRotations": [state.accuracy[0]],
		"rlnAccuracyTranslationsAngst": [state.accuracy[1] * pixel_size],
		"rlnEstimatedResolution": [resolution_of(state.shell, imaging)],
	})
	signal = pd.DataFrame({
		"rlnSpectralIndex": shells,
		"rlnResolution": frequency,
		"rlnAngstromResolution": period,
		"rlnSsnrMap": state.data_vs_prior,
		"rlnGoldStandardFsc": state.correlation,
	})
	scale = pd.DataFrame({
		"rlnGroupNumber": np.arange(len(groups.names)) + 1,
		"rlnGroupName": groups.names,
		"rlnGroupNrParticles": groups.sizes,
		"rlnGroupScaleCorrection": scales,
	})
	noise = pd.DataFrame({
		"rlnSpectralIndex": shells,
		"rlnResolution": frequency,
		"rlnSigma2Noise": variance / unit,
	})
	starfile.write(
		{
			"model_general": general,
			"model_classes": classes,
			"model_class_1": signal,
			"model_groups": scale,
			"model_optics_group_1": noise,
		},
		output,
		float_format="%.6g",
		overwrite=True,
	)


def write_sampling(sampling: Sampling, output: Path) -> None:
	"""Write the search of an iteration in the table of RELION."""
	general = {
		"rlnHealpixOrder": sampling.order,
		"rlnSymmetryGroup": "C1",
		"rlnPsiStep": sampling.step,
		"rlnOffsetRange": sampling.offset_range,
		"rlnOffsetStep": sampling.offset_step,
		"rlnSamplingPerturbInstance": sampling.perturbation,
		"rlnSamplingPerturbFactor": LARGEST_PERTURBATION,
	}
	starfile.write({"sampling_general": general}, output, overwrite=True)


# -- Device ---------------------------------------------------------------

HOST = rexlib.hardware.MemoryResourceAffinity.host
FLOAT32 = rexlib.NumericalType.float32
FLOAT64 = rexlib.NumericalType.float64
INT64 = rexlib.NumericalType.int64
COMPLEX64 = rexlib.NumericalType.complex_float32
NUMERICAL_TYPES = {
	np.dtype(np.float32): FLOAT32,
	np.dtype(np.int64): INT64,
}


def open_device(arguments: argparse.Namespace):
	"""Activate the device the command line names."""
	if arguments.device == "cpu":
		return rexlib.device(
			rexlib.cpu.create_cpu_device_session(arguments.threads)
		)
	return rexlib.device(arguments.device)


def make_copy_context(compute: rexlib.dispatch.ExecutionContext):
	"""Derive a context of the same device that submits to a queue of its own."""
	device_context = compute.device_context
	queue = device_context.device_session.device.create_command_queue()
	return compute.with_device_context(device_context.on_queue(queue))


def make_staging_allocator(context: rexlib.dispatch.ExecutionContext):
	"""Make the allocator of the arrays vitrio reads into.

	They are `rexlib.Array`s in memory of the host affinity of a context. On
	a device with memory of its own that memory is page locked, which the
	device copies from asynchronously and at the speed of the bus. On the CPU
	it is the memory the computation uses, and the copy is an alias.
	"""
	def allocate(shape: tuple[int, ...], dtype: np.dtype) -> rexlib.Array:
		return rexlib.empty(
			list(shape), NUMERICAL_TYPES[np.dtype(dtype)],
			affinity=HOST, context=context,
		)

	return allocate


def to_device_array(
	values: np.ndarray, context: rexlib.dispatch.ExecutionContext
) -> rexlib.Array:
	"""Copy values of the host to the device of a context, as float32."""
	values = np.asarray(values, dtype=REAL)
	staging = rexlib.empty(
		list(values.shape), FLOAT32, affinity=HOST, context=context,
	)
	np.asarray(staging)[...] = values
	return rexlib.to_device(staging, context=context)


def to_host_array(array: rexlib.Array) -> np.ndarray:
	"""Read an array of the device, once it is computed."""
	return np.asarray(rexlib.to_host(array))


def scalar(
	value: float, data_type: rexlib.NumericalType = FLOAT32
) -> rexlib.Array:
	"""Make an array of one element on the device, to compute with."""
	return rexlib.full([1], value, data_type)


# -- Orientations and shifts ----------------------------------------------

def euler_matrices(rot, tilt, psi) -> np.ndarray:
	"""Make RELION's ZYZ Euler matrices, which map the volume to the image."""
	a, b, g = (
		np.radians(np.asarray(v, dtype=np.float64)) for v in (rot, tilt, psi)
	)
	ca, sa, cb, sb = np.cos(a), np.sin(a), np.cos(b), np.sin(b)
	cg, sg = np.cos(g), np.sin(g)
	cc, cs, sc, ss = cb * ca, cb * sa, sb * ca, sb * sa
	return np.stack([
		np.stack([cg * cc - sg * sa, cg * cs + sg * ca, -cg * sb], axis=-1),
		np.stack([-sg * cc - cg * sa, -sg * cs + cg * ca, sg * sb], axis=-1),
		np.stack([sc, ss, cb], axis=-1),
	], axis=-2)


def euler_angles(matrices: np.ndarray):
	"""Get RELION's ZYZ Euler angles of matrices, in degrees.

	The inverse of `euler_matrices`. Where the tilt is 0 or 180 degrees
	only the sum or the difference of the other two angles is defined, and
	the first one is taken as 0.
	"""
	m = np.asarray(matrices, dtype=np.float64)
	sine = np.hypot(m[..., 2, 0], m[..., 2, 1])
	tilt = np.arctan2(sine, m[..., 2, 2])
	defined = sine > np.finfo(REAL).eps
	rot = np.where(defined, np.arctan2(m[..., 2, 1], m[..., 2, 0]), 0.0)
	upright = np.sign(m[..., 2, 2])
	psi = np.where(
		defined,
		np.arctan2(m[..., 1, 2], -m[..., 0, 2]),
		np.arctan2(-upright * m[..., 1, 0], upright * m[..., 0, 0]),
	)
	return np.degrees(rot), np.degrees(tilt), np.degrees(psi)


def rotate_about(vectors: np.ndarray) -> np.ndarray:
	"""Make the rotations about vectors, by their lengths in radians."""
	vectors = np.asarray(vectors, dtype=np.float64)
	angle = np.linalg.norm(vectors, axis=-1)[..., None, None]
	with np.errstate(invalid="ignore", divide="ignore"):
		x, y, z = np.moveaxis(
			np.where(angle[..., 0] > 0, vectors / angle[..., 0], 0.0), -1, 0
		)
	zero = np.zeros_like(x)
	cross = np.stack([
		np.stack([zero, -z, y], axis=-1),
		np.stack([z, zero, -x], axis=-1),
		np.stack([-y, x, zero], axis=-1),
	], axis=-2)
	return (
		np.eye(3) + np.sin(angle) * cross
		+ (1 - np.cos(angle)) * cross @ cross
	)


def healpix_directions(order: int) -> tuple[np.ndarray, np.ndarray]:
	"""Get the rot and tilt of the pixels of a HEALPix grid, in degrees.

	The `12 * 4 ** order` pixels of equal area, ring by ring from the north
	pole.
	"""
	side = 2**order
	ring = np.arange(1, 4 * side)
	from_pole = np.minimum(ring, 4 * side - ring)
	polar = from_pole < side
	count = 4 * np.minimum(from_pole, side)
	height = np.where(
		polar, 1 - from_pole**2 / (3 * side**2), 4 / 3 - 2 * ring / (3 * side)
	)
	height = np.where(polar & (ring > 2 * side), -height, height)
	start = np.where(polar | ((ring + side) % 2 == 0), 0.5, 0.0)

	of_pixel = np.repeat(np.arange(len(ring)), count)
	place = np.arange(count.sum()) - np.repeat(np.cumsum(count) - count, count)
	rot = (place + start[of_pixel]) * 360 / count[of_pixel]
	return rot, np.degrees(np.arccos(height[of_pixel]))


def make_orientations(sampling: Sampling) -> np.ndarray:
	"""Make the rotations of a global search.

	Every direction of the HEALPix grid takes every in-plane angle a step
	apart. As in RELION, the whole grid is turned by a fraction of the step
	that changes with the iteration.
	"""
	step = sampling.step
	rot, tilt = healpix_directions(sampling.order)
	in_plane = round(360 / step)
	psi = np.arange(in_plane) * step
	matrices = euler_matrices(
		np.repeat(rot, in_plane), np.repeat(tilt, in_plane),
		np.tile(psi, len(rot))
	)
	turn = sampling.perturbation * step
	return matrices @ euler_matrices(turn, turn, turn)


def make_shifts(sampling: Sampling) -> np.ndarray:
	"""Make the shifts (x, y) on a grid, up to a distance from no shift.

	The grid is moved by the fraction of its step that the orientations
	are turned by.
	"""
	step, reach = sampling.offset_step, sampling.offset_range
	count = math.ceil(reach / step)
	axis = np.arange(-count, count + 1) * step
	x, y = np.meshgrid(axis, axis)
	inside = x**2 + y**2 < reach**2 + 1e-3
	shifts = np.stack([x[inside], y[inside]], axis=-1)
	return shifts + sampling.perturbation * step


def make_local_rotations(sampling: Sampling) -> tuple[np.ndarray, np.ndarray]:
	"""Make the rotations of a search around a pose, and their priors.

	The rotations are about vectors on a grid of the step of the search, in
	the frame of the image: the first two components tilt the viewing
	direction and the third turns the image in its plane. The prior is a
	Gaussian of the tilt and of the turn, a step wide, and the grid reaches
	3 times as far, as RELION's local searches. The grid is moved by a
	fraction of its step that changes with the iteration.
	"""
	step = math.radians(sampling.step)
	reach = PRIOR_REACH * step
	count = math.ceil(PRIOR_REACH) + 1
	axis = (np.arange(-count, count + 1) + sampling.perturbation) * step
	x, y, z = (
		each.ravel() for each in np.meshgrid(axis, axis, axis, indexing="ij")
	)
	inside = (x**2 + y**2 <= reach**2) & (np.abs(z) <= reach)
	vectors = np.stack([x[inside], y[inside], z[inside]], axis=-1)
	prior = -0.5 * (vectors**2).sum(axis=-1) / step**2
	return rotate_about(vectors), prior


def make_child_rotations(step: float) -> np.ndarray:
	"""Make the eight rotations that refine an orientation of the search.

	They turn by a quarter of the step, one way or the other, about each
	axis of the image: two about the viewing direction and four that tilt
	it.
	"""
	signs = np.array(list(np.ndindex(2, 2, 2))) * 2.0 - 1.0
	return rotate_about(signs * math.radians(step) / 4)


def make_child_shifts(step: float) -> np.ndarray:
	"""Make the four shifts that refine a shift of the search."""
	quarter = step / 4
	return np.array(
		[[x, y] for x in (-quarter, quarter) for y in (-quarter, quarter)]
	)


def order_by_direction(matrices: np.ndarray, cell: int) -> np.ndarray:
	"""Order particles so that neighbours view the volume from nearby.

	A central slice is the same plane seen from either side, so a viewing
	direction counts with its opposite. The half sphere of the directions
	is cut in bands of tilt, each as wide as a square that holds `cell`
	particles on average, and a band is walked along the rot, back and
	forth from one band to the next.
	"""
	direction = matrices[:, 2, :].astype(np.float64)
	direction = direction * np.where(direction[:, 2:] < 0, -1.0, 1.0)
	tilt = np.arccos(np.clip(direction[:, 2], -1, 1))
	rot = np.arctan2(direction[:, 1], direction[:, 0])
	width = math.sqrt(2 * math.pi * cell / max(len(matrices), 1))
	band = np.floor(tilt / width).astype(np.int64)
	return np.lexsort((np.where(band % 2 == 0, rot, -rot), band))


def make_ladder(rungs: tuple[tuple[float, float], ...], top: float):
	"""Make increasing values whose step grows with them, up to a top."""
	values = [0.0]
	while values[-1] < top:
		step = next(step for limit, step in rungs if values[-1] < limit)
		values.append(round(values[-1] + step, 6))
	return np.array(values[1:])


ANGLE_LADDER = make_ladder(
	((0.2, 0.05), (1, 0.1), (2, 0.2), (5, 0.5), (10, 1), (20, 2),
		(math.inf, 5)),
	30,
)
SHIFT_LADDER = make_ladder(((1, 0.1), (2, 0.2), (5, 0.5), (math.inf, 1)), 10)


# -- What an iteration works with -----------------------------------------

@dataclasses.dataclass(frozen=True)
class Imaging:
	"""What the particles of a run share.

	`diameter` is that of the masks, in angstroms.
	"""

	size: int
	pixel_size: float
	optics: rexlib.em.CtfOptics
	window: rexlib.em.GriddingWindow
	diameter: float


@dataclasses.dataclass(frozen=True)
class Groups:
	"""The groups of particles that get a scale each.

	`names` names each group, `sizes` counts its particles and `index`
	tells the group of each particle.
	"""

	names: list[str]
	sizes: np.ndarray
	index: np.ndarray


@dataclasses.dataclass
class Poses:
	"""What is known of each particle, on the host.

	The matrix and the origin, in pixels, of its best hypothesis, the norm
	of its noise, the posterior probability of the best hypothesis and the
	number of hypotheses of the coarse pass that were refined.
	"""

	matrices: np.ndarray
	origins: np.ndarray
	norms: np.ndarray
	probabilities: np.ndarray
	significant: np.ndarray


@dataclasses.dataclass
class Sampling:
	"""The search of an iteration.

	`order` is the HEALPix order of the orientations of the coarse pass,
	and the shifts of that pass are `offset_step` apart up to
	`offset_range`, in pixels. From the order `local_order` on, the search
	is around the pose of each particle. `perturbation` is the fraction of
	a step the grids are moved by.
	"""

	order: int
	offset_range: float
	offset_step: float
	local_order: int
	perturbation: float = 0.0

	@property
	def step(self) -> float:
		"""The step between orientations of the coarse pass, in degrees."""
		return 60 / 2**self.order

	@property
	def local(self) -> bool:
		"""Whether the search is around the pose of each particle."""
		return self.order >= self.local_order


@dataclasses.dataclass(frozen=True)
class Sizes:
	"""The sizes of an iteration.

	The particles are compared at `fine` pixels, and at `coarse` in the
	coarse pass. The half spectra of the references and of the sums have
	`volume` voxels along an axis, the padding times `fine`, and the map
	`padded`, the padding times the size of the particles.
	"""

	fine: int
	coarse: int
	volume: int
	padded: int


@dataclasses.dataclass
class Half:
	"""The model of a half, on the host.

	`variance` is the mean of the squared amplitudes of the noise over
	each frequency shell of the spectrum of a particle, and `scales` holds
	the scale of each group: its particles are that many times their
	projections.
	"""

	variance: np.ndarray
	scales: np.ndarray


@dataclasses.dataclass
class State:
	"""What one iteration leaves to the next, on the host.

	`shell` is the last frequency shell the half-maps agree at, and
	`correlation` and `data_vs_prior` their Fourier shell correlation and
	how much the particles weigh against the prior, for each shell of an
	image. `sigma_offset` is the width of the prior of the origins, in
	pixels, `norm_average` the mean norm of the particles, `probability`
	the mean posterior probability of their best hypotheses and `accuracy`
	the smallest rotation, in degrees, and shift, in pixels, that the data
	tell apart. `shells_ahead` is how many shells beyond `shell` the
	particles are compared at. The rest counts what stopped changing.
	"""

	sampling: Sampling
	halves: list[Half]
	sizes: Sizes
	shell: int
	correlation: np.ndarray
	data_vs_prior: np.ndarray
	sigma_offset: float
	norm_average: float = 1.0
	probability: float = 0.0
	accuracy: tuple[float, float] = (UNMEASURED_CHANGE, UNMEASURED_CHANGE)
	shells_ahead: int = FIRST_SHELLS_AHEAD
	correlated_at_limit: bool = False
	fine_enough: bool = False
	without_gain: int = 0
	without_change: int = 0
	changes: tuple[float, float] = (UNMEASURED_CHANGE, UNMEASURED_CHANGE)
	smallest_changes: tuple[float, float] = (
		UNMEASURED_CHANGE, UNMEASURED_CHANGE
	)


@dataclasses.dataclass(frozen=True)
class Reference:
	"""The half spectrum of a padded reference, and what matches it.

	The operations that read slices of a volume keep a copy of it, prepared
	for that and about as large, in the program cache of their dispatcher.
	`context` has a dispatcher of its own, so that the copy is gone from the
	device with the reference.
	"""

	spectrum: rexlib.Array
	context: rexlib.dispatch.ExecutionContext


@dataclasses.dataclass(frozen=True)
class Search:
	"""The hypotheses of an iteration, on the device.

	Lengths are in pixels of the size of the fine pass, `pixel_size`, and
	`coarse_pixel_size` is that of the coarse pass. `scale` takes a length
	from the first to the second.

	A global search holds `transforms`, of shape (orientations, 1, 3, 4),
	the same for every particle. A local one holds `rotations`, of shape
	(orientations, 3, 3), which multiply the matrix of each particle, and
	`orientation_prior`, of shape (1, orientations). Both are scaled for
	the coarse pass, and `child_rotations` take the scale out as they
	refine an orientation. `shifts` are the shifts of the coarse pass, and
	`offsets` the same for the size of that pass. `child_shifts` refine a
	shift.

	`offset_precision` is minus one over twice the variance of the prior of
	the origins. At most `candidates` hypotheses of the coarse pass are
	refined for a particle, those that hold the posterior probability
	`mass`, and a hypothesis of the fine pass is kept above the probability
	`floor`. With `correlation` the best cross-correlation takes all the
	probability, in place of the likelihood.
	"""

	pixel_size: float
	coarse_pixel_size: float
	scale: float
	transforms: rexlib.Array | None
	rotations: rexlib.Array | None
	orientation_prior: rexlib.Array | None
	orientations: int
	shifts: rexlib.Array
	offsets: rexlib.Array
	child_rotations: rexlib.Array
	child_shifts: rexlib.Array
	offset_precision: rexlib.Array
	candidates: int
	mass: rexlib.Array
	floor: rexlib.Array
	correlation: bool
	zero: rexlib.Array
	never: rexlib.Array
	shift_count: rexlib.Array
	child_shift_count: rexlib.Array
	child_rotation_count: rexlib.Array
	no_image: rexlib.Array
	no_shift: rexlib.Array


@dataclasses.dataclass(frozen=True)
class Shells:
	"""What every batch of a half takes for each frequency shell.

	`fine` and `coarse` hold the weight of each shell in the scores of a
	pass and `insert` in the sums of the map, all for a scale of 1.
	`measured` is 1 for the shells the particles are compared with their
	projections at, and `selected` for those the scales are found over.
	`frequencies` counts the frequencies of each shell of a whole image.
	"""

	fine: rexlib.Array
	coarse: rexlib.Array
	insert: rexlib.Array
	measured: rexlib.Array
	selected: rexlib.Array
	frequencies: rexlib.Array


@dataclasses.dataclass(frozen=True)
class Spectra:
	"""The particles of a batch at the size of a pass.

	`images` are their half spectra, centred and divided by the scale of
	each, `weights` the weight of each frequency shell in the scores of the
	pass for each particle, of shape (particles, shells), and `pixel_size`
	the size of a pixel at that size.
	"""

	images: rexlib.Array
	weights: rexlib.Array
	pixel_size: float


@dataclasses.dataclass(frozen=True)
class Children:
	"""The hypotheses of the fine pass of a batch of particles.

	`transforms` has the shape (particles, candidates, rotations, 1, 3, 4)
	and `shifts` (particles, candidates, 1, shifts, 2). `prior` is that of
	the candidate for the children of a candidate that is refined and
	minus infinity for the others, and `significant` counts the candidates
	refined for each particle.
	"""

	transforms: rexlib.Array
	shifts: rexlib.Array
	prior: rexlib.Array
	significant: rexlib.Array


@dataclasses.dataclass(frozen=True)
class Findings:
	"""What is found for each particle, on the device, one row for each.

	`transforms` and `shifts` are those of its best hypothesis,
	`probabilities` the posterior probability of that hypothesis and
	`significant` the number of hypotheses of the coarse pass that were
	refined. `products` and `powers` add the product of the particle and
	its projections and the power of the projections over the shells the
	scales are found over, and `cross` and `projected` over every shell.
	`image_power` is the power of the particle.
	"""

	transforms: rexlib.Array
	shifts: rexlib.Array
	probabilities: rexlib.Array
	significant: rexlib.Array
	products: rexlib.Array
	powers: rexlib.Array
	cross: rexlib.Array
	projected: rexlib.Array
	image_power: rexlib.Array

	def rows(self, rows: slice) -> Findings:
		"""View the rows of some of the particles."""
		return Findings(*(
			rexlib.subarray(getattr(self, field.name), rows)
			for field in dataclasses.fields(self)
		))


@dataclasses.dataclass(frozen=True)
class Accumulators:
	"""The sums of a half over its particles, on the device.

	`numerator` and `denominator` are the half spectra the next map is the
	quotient of. The rest adds up for each frequency shell, in double
	precision: `image_power` the mean power of the particles, `cross` their
	product with their projections and `projected` the power of the
	projections.
	"""

	numerator: rexlib.Array
	denominator: rexlib.Array
	image_power: rexlib.Array
	cross: rexlib.Array
	projected: rexlib.Array


@dataclasses.dataclass(frozen=True)
class Correlation:
	"""The sums of `correlate_ctf_slices` for a batch of particles.

	`cross` and `power` have the shape (particles, shells).
	"""

	cross: rexlib.Array
	power: rexlib.Array


@dataclasses.dataclass(frozen=True)
class Masks:
	"""The soft masks of the particles and of the maps, on the device."""

	image: rexlib.Array
	volume: rexlib.Array


@dataclasses.dataclass(frozen=True)
class Alignment:
	"""What the particles of a half are aligned with in an iteration."""

	reference: Reference
	masks: Masks
	shells: Shells
	search: Search
	sizes: Sizes
	imaging: Imaging


def make_window(name: str) -> rexlib.em.GriddingWindow:
	"""Make the gridding window that a name of the command line names."""
	if name == "nearest":
		return rexlib.em.GriddingWindow.nearest()
	if name == "linear":
		return rexlib.em.GriddingWindow.linear()
	return rexlib.em.GriddingWindow.kaiser_bessel(half_width=2.0, shape=9.0)


def resolution_of(shell: int, imaging: Imaging) -> float:
	"""Get the resolution of a frequency shell of an image, in angstroms."""
	if shell <= 0:
		return UNDEFINED_RESOLUTION
	return imaging.size * imaging.pixel_size / shell


def make_soft_mask(size: int, axes: int, radius: float) -> np.ndarray:
	"""Make a mask that is 1 within a radius and falls to 0 over an edge.

	The edge is a raised cosine of `MASK_EDGE` pixels outside the radius,
	as RELION's.
	"""
	axis = (np.arange(size) - size // 2) ** 2
	squared = axis
	for _ in range(axes - 1):
		squared = squared[..., None] + axis
	beyond = np.clip((np.sqrt(squared) - radius) / MASK_EDGE, 0, 1)
	return (0.5 + 0.5 * np.cos(np.pi * beyond)).astype(REAL)


def make_masks(
	imaging: Imaging, copy: rexlib.dispatch.ExecutionContext
) -> Masks:
	"""Make the masks of the diameter of the particles."""
	radius = imaging.diameter / (2 * imaging.pixel_size)
	return Masks(
		image=to_device_array(make_soft_mask(imaging.size, 2, radius), copy),
		volume=to_device_array(make_soft_mask(imaging.size, 3, radius), copy),
	)


def make_low_pass(size: int, shell: float) -> np.ndarray:
	"""Make the filter that keeps the shells below one, for each shell.

	It falls from 1 to 0 as a raised cosine over `FILTER_EDGE` shells from
	one shell before the cut, as RELION's.
	"""
	shells = np.arange(size // 2 + 1)
	beyond = np.clip((shells - (shell - 1)) / FILTER_EDGE, 0, 1)
	return 0.5 + 0.5 * np.cos(np.pi * beyond)


def multiply_spectrum(spectrum: rexlib.Array, factor: rexlib.Array) -> None:
	"""Multiply a spectrum by a real array, in place."""
	for part in (rexlib.real(spectrum), rexlib.imag(spectrum)):
		rexlib.multiply(part, factor, out=part)


def low_pass(
	volume: rexlib.Array, shell: float,
	copy: rexlib.dispatch.ExecutionContext,
) -> rexlib.Array:
	"""Filter a map to the shells below one."""
	size = volume.shape[0]
	spectrum = rexlib.rfft3(volume)
	profile = to_device_array(make_low_pass(size, shell), copy)
	multiply_spectrum(
		spectrum, rexlib.em.radial_half_spectrum_3d(profile, size)
	)
	return rexlib.irfft3(spectrum, size)


def resize_half_spectrum_3d(
	spectrum: rexlib.Array, extent: int
) -> rexlib.Array:
	"""Sample the half spectrum of a volume on another extent.

	The rule of `rexlib.em.resize_half_spectrum_2d`: every element of the
	result is the element of `spectrum` at its frequency, and 0 when
	`spectrum` does not hold it. The elements are not scaled. The four
	blocks of frequencies of one sign along the first two axes are copied
	one after the other.
	"""
	old = spectrum.shape[0]
	if old == extent:
		return spectrum
	result = rexlib.zeros(
		[extent, extent, extent // 2 + 1], spectrum.data_type
	)
	kept = min(old, extent) // 2
	blocks = (
		(slice(0, kept), slice(0, kept)),
		(slice(old - kept, old), slice(extent - kept, extent)),
	)
	columns = slice(0, kept + 1)
	for source_z, target_z in blocks:
		for source_y, target_y in blocks:
			rexlib.copy(
				rexlib.subarray(spectrum, (source_z, source_y, columns)),
				out=rexlib.subarray(result, (target_z, target_y, columns)),
			)
	return result


def read_reference(
	path: Path, imaging: Imaging, copy: rexlib.dispatch.ExecutionContext
) -> rexlib.Array:
	"""Read the first reference, on the device."""
	size = imaging.size
	volume = np.asarray(vio.read(str(path), data_type=REAL))
	if volume.shape != (size,) * 3:
		message = (
			f"The reference has the shape {volume.shape}, "
			f"and the particles a box of {size} px"
		)
		raise SystemExit(message)
	return to_device_array(volume, copy)


def make_reference(
	volume: rexlib.Array, imaging: Imaging, sizes: Sizes
) -> Reference:
	"""Make the half spectrum of a padded map, up to the size of an iteration.

	`match_ctf_slices` interpolates the spectrum with the gridding window,
	which multiplies the volume by the transform of the window. The map is
	divided by it first. The spectrum is cropped to the frequencies the
	iteration compares, which is the spectrum of the map sampled as
	coarsely as the particles are.
	"""
	size, big = imaging.size, sizes.padded
	padded = rexlib.zeros([big] * 3, FLOAT32)
	start = big // 2 - size // 2
	rexlib.em.correct_gridding_3d(
		volume, imaging.window, big,
		out=rexlib.subarray(padded, (slice(start, start + size),) * 3),
	)
	service = rexlib.dispatch.get_program_service(
		rexlib.get_default_catalog()
	)
	return Reference(
		spectrum=resize_half_spectrum_3d(rexlib.rfft3(padded), sizes.volume),
		context=rexlib.get_active_execution_context().with_dispatcher(
			rexlib.dispatch.make_eager_dispatcher(service)
		),
	)


def choose_sizes(
	state: State, imaging: Imaging, pad: float, last: bool
) -> Sizes:
	"""Choose the sizes of an iteration, as RELION does.

	The particles are compared some shells beyond the last one the
	half-maps agree at, and a quarter of the box beyond it once the maps
	agree at the limit. The coarse pass compares what its angular step
	tells apart across the particle. The last iteration compares all.
	"""
	size = imaging.size
	leap = (
		state.probability > CONFIDENT_PROBABILITY
		and state.correlated_at_limit
	)
	ahead = round(0.25 * size / 2) if leap else state.shells_ahead
	fine = size if last else min(2 * (state.shell + ahead), size)
	return Sizes(
		fine=fine,
		coarse=choose_coarse_size(state.sampling, imaging, fine),
		volume=round(pad * fine / 2) * 2,
		padded=round(pad * size / 2) * 2,
	)


def choose_coarse_size(sampling: Sampling, imaging: Imaging, fine: int) -> int:
	"""Choose the size of the coarse pass of a search, as RELION does.

	What its angular step tells apart across the particle, and no less than
	the first shells with a prior.
	"""
	told_apart = sampling.step / 360 * math.pi * imaging.diameter / 1.2
	coarse = 2 * math.ceil(imaging.size * imaging.pixel_size / told_apart)
	return min(max(coarse, 2 * (FIRST_PRIOR_SHELL + 1)), fine)


def make_search(
	state: State, imaging: Imaging, arguments: argparse.Namespace,
	correlation: bool, copy: rexlib.dispatch.ExecutionContext,
) -> Search:
	"""Make the hypotheses of the search of an iteration.

	The particles are cropped in Fourier space, twice. A frequency of a
	cropped image is the same frequency of the image, so a shift and the
	pixel size are scaled by the ratio of the sizes. The references hold
	the frequencies of the fine pass, whose transforms are rotations, and
	those of the coarse pass are scaled as its shifts are.
	"""
	sampling, sizes = state.sampling, state.sizes
	shrink = sizes.fine / imaging.size
	scale = sizes.coarse / sizes.fine
	shifts = make_shifts(sampling) * shrink
	centre = (sizes.fine // 2) * scale - sizes.coarse // 2
	transforms, rotations, prior = None, None, None
	if sampling.local:
		matrices, logarithms = make_local_rotations(sampling)
		rotations = to_device_array(matrices * scale, copy)
		prior = to_device_array(logarithms[None], copy)
	else:
		turns = make_orientations(sampling)
		matrices = np.zeros((len(turns), 1, 3, 4))
		matrices[:, 0, :, :3] = turns * scale
		transforms = to_device_array(matrices, copy)

	children = make_child_rotations(sampling.step) / scale
	child_shifts = make_child_shifts(sampling.offset_step) * shrink
	candidates = 1 if correlation else min(
		arguments.candidates, len(matrices) * len(shifts)
	)
	hypotheses = candidates * len(children) * len(child_shifts)
	deviation = state.sigma_offset * shrink
	return Search(
		pixel_size=imaging.pixel_size / shrink,
		coarse_pixel_size=imaging.pixel_size / (shrink * scale),
		scale=scale,
		transforms=transforms,
		rotations=rotations,
		orientation_prior=prior,
		orientations=len(matrices),
		shifts=to_device_array(shifts, copy),
		offsets=to_device_array(shifts * scale + centre, copy),
		child_rotations=to_device_array(children[:, None], copy),
		child_shifts=to_device_array(child_shifts, copy),
		offset_precision=scalar(
			0.0 if correlation else -0.5 / deviation**2
		),
		candidates=candidates,
		mass=scalar(arguments.mass),
		floor=scalar((1 - arguments.mass) / hypotheses),
		correlation=correlation,
		zero=scalar(0),
		never=scalar(-math.inf),
		shift_count=scalar(len(shifts), INT64),
		child_shift_count=scalar(len(child_shifts), INT64),
		child_rotation_count=scalar(len(children), INT64),
		no_image=rexlib.zeros([1, 1], COMPLEX64),
		no_shift=rexlib.zeros([2], FLOAT32),
	)


def replace_negatives(variance: np.ndarray) -> np.ndarray:
	"""Give a shell without a positive variance that of a shell that has one.

	The last such shell before it, or the first one after it when there is
	none before, as RELION does.
	"""
	positive = np.flatnonzero(variance > 0)
	if len(positive) == 0:
		message = "The particles have no power to estimate the noise from"
		raise SystemExit(message)
	before = np.searchsorted(positive, np.arange(len(variance)), "right")
	return variance[positive[np.maximum(before - 1, 0)]]


def count_frequencies(size: int) -> np.ndarray:
	"""Count the frequencies of the spectrum of an image in each shell.

	As `rexlib.em.half_spectrum_radial_average_2d` counts them: a
	frequency of the half spectrum counts twice when it also stands for its
	opposite.
	"""
	rows = np.fft.fftfreq(size) * size
	columns = np.fft.rfftfreq(size) * size
	shell = np.floor(np.hypot(rows[:, None], columns) + 0.5).astype(int)
	twice = (columns > 0) & (columns < size / 2)
	weight = np.broadcast_to(np.where(twice, 2.0, 1.0), shell.shape)
	inside = shell <= size // 2
	return np.bincount(shell[inside], weight[inside])


def make_shells(
	half: Half, state: State, imaging: Imaging, correlation: bool,
	copy: rexlib.dispatch.ExecutionContext,
) -> Shells:
	"""Make what every batch of a half takes for each frequency shell.

	The weight of a shell is one over twice the variance of its noise: the
	scores add over the whole spectrum, which holds every independent
	frequency twice. Shell 0 is not compared, as in RELION: the mean of an
	image says nothing about its orientation. A pass compares the shells
	below the Nyquist frequency of its size. The cross-correlation weighs
	every shell the same, shell 0 too.
	"""
	sizes = state.sizes
	fine, coarse = sizes.fine // 2 + 1, sizes.coarse // 2 + 1
	weights = 0.5 / half.variance
	compared = np.ones_like(weights) if correlation else weights.copy()
	compared[0] = 1.0 if correlation else 0.0

	def below_nyquist(profile: np.ndarray, shells: int) -> rexlib.Array:
		kept = profile[:shells].copy()
		kept[shells - 1:] = 0
		return to_device_array(kept, copy)

	return Shells(
		fine=below_nyquist(compared, fine),
		coarse=below_nyquist(compared, coarse),
		insert=below_nyquist(2 * weights, fine),
		measured=below_nyquist(np.ones_like(weights), fine),
		selected=below_nyquist(
			(state.data_vs_prior > SCALED_DATA_VS_PRIOR).astype(REAL), fine
		),
		frequencies=to_device_array(count_frequencies(imaging.size), copy),
	)


# -- Expectation ----------------------------------------------------------

def transform(batch: Batch, work: Alignment) -> None:
	"""Take the particles of a batch to Fourier space, at the sizes compared.

	A particle is masked, brought to the mean norm and divided by the scale
	of its group, and its shells weigh the scale squared more: the same as
	multiplying its projections by the scale. It is moved by its origin
	once cropped.
	"""
	count, shells, search = len(batch), work.shells, work.search
	images = batch.images * work.masks.image
	rexlib.multiply(
		images, rexlib.reshape(batch.factor, (count, 1, 1)), out=images
	)
	whole = rexlib.rfft2(images)
	batch.power = rexlib.em.half_spectrum_radial_average_2d(
		rexlib.square(rexlib.abs(whole))
	)
	spectra = rexlib.em.translate_half_spectrum_2d(
		rexlib.em.resize_half_spectrum_2d(whole, work.sizes.fine),
		batch.origins,
	)
	batch.spectra = spectra
	batch.scale2 = rexlib.square(batch.scale)
	batch.fine = Spectra(
		spectra, shells.fine * batch.scale2, search.pixel_size
	)
	batch.coarse = Spectra(
		rexlib.em.resize_half_spectrum_2d(spectra, work.sizes.coarse),
		shells.coarse * batch.scale2,
		search.coarse_pixel_size,
	)


def score(
	prior: rexlib.Array,
	spectra: Spectra,
	transforms: rexlib.Array,
	shifts: rexlib.Array,
	batch: Batch,
	work: Alignment,
	weight_precision: str = "exact",
) -> rexlib.Array:
	"""Add the score of every hypothesis of a batch to its prior.

	The images, the CTF parameters and the weights are those of each
	particle, and take the axes of the hypotheses of a particle after
	theirs.
	"""
	each_particle = (slice(None), *(None,) * (len(prior.shape) - 1))
	return rexlib.em.match_ctf_slices(
		prior,
		rexlib.subarray(spectra.images, each_particle),
		work.reference.spectrum,
		transforms,
		shifts,
		rexlib.subarray(batch.ctf, each_particle),
		rexlib.subarray(spectra.weights, each_particle),
		work.imaging.window,
		work.imaging.optics,
		spectra.pixel_size,
		context=work.reference.context,
		weight_precision=weight_precision,
	)


def take_best_correlation(
	scores: rexlib.Array,
	spectra: Spectra,
	transforms: rexlib.Array,
	batch: Batch,
	work: Alignment,
) -> rexlib.Array:
	"""Give the hypothesis of the best cross-correlation a score of 0.

	And minus infinity to the others of its particle. The score of a
	hypothesis is twice the product of the image and the projection minus
	the power of the projection, and the score of an image of zeros is
	minus that power. So their sum over the square root of the power grows
	as the cross-correlation does.
	"""
	search = work.search
	blank = Spectra(
		rexlib.broadcast_to(
			search.no_image, (1, *spectra.images.shape[-2:])
		),
		spectra.weights,
		spectra.pixel_size,
	)
	nothing = rexlib.broadcast_to(search.zero, (*scores.shape[:-1], 1))
	power = rexlib.negate(
		score(nothing, blank, transforms, search.no_shift, batch, work)
	)
	correlation = (scores + power) / rexlib.sqrt(power)
	best = rexlib.amax(
		correlation, axes=tuple(range(1, len(scores.shape))),
		keep_dimensions=True,
	)
	return rexlib.where(
		rexlib.greater_equal(correlation, best), search.zero, search.never
	)


def weigh_offsets(batch: Batch, search: Search) -> rexlib.Array:
	"""Get the logarithm of the prior of each shift of each particle.

	A Gaussian of the origin the shift leaves the particle with, around the
	centre of its image, as in RELION. The shape is (particles, shifts).
	"""
	origins = (
		rexlib.subarray(batch.origins, (slice(None), None)) - search.shifts
	)
	return rexlib.vecdot(origins, origins) * search.offset_precision


def match_coarse(
	batch: Batch, work: Alignment
) -> tuple[rexlib.Array, rexlib.Array, rexlib.Array]:
	"""Score every particle at every orientation and shift of the search.

	Returns the scores, of shape (particles, orientations, shifts), the
	prior of the shifts and the transforms of the orientations. In a
	global search only the transforms change along the orientations, so a
	slice of the reference is extracted once for all the particles and
	shifts. In a local one every particle has orientations of its own,
	around its pose.

	The pass only ranks the hypotheses, so the linear window may weigh the
	voxels coarsely where the device has a faster way to.
	"""
	search = work.search
	count, orientations = len(batch), search.orientations
	offset_prior = weigh_offsets(batch, search)
	shifts = offset_prior.shape[1]
	prior = rexlib.reshape(offset_prior, (count, 1, shifts))
	if search.rotations is None:
		transforms = search.transforms
	else:
		transforms = rexlib.reshape(
			rexlib.matmul(
				search.rotations,
				rexlib.subarray(batch.matrices, (slice(None), None)),
			),
			(count, orientations, 1, 3, 4),
		)
		prior = prior + rexlib.reshape(
			search.orientation_prior, (1, orientations, 1)
		)
	scores = score(
		rexlib.broadcast_to(prior, (count, orientations, shifts)),
		batch.coarse, transforms, search.offsets, batch, work,
		weight_precision="coarse",
	)
	if search.correlation:
		scores = take_best_correlation(
			scores, batch.coarse, transforms, batch, work
		)
	return scores, offset_prior, transforms


def refine_candidates(
	scores: rexlib.Array, offset_prior: rexlib.Array,
	transforms: rexlib.Array, search: Search,
) -> Children:
	"""Make the hypotheses of the fine pass from the scores of the coarse one.

	The best hypotheses of each particle are its candidates, in decreasing
	order of posterior probability. A candidate is refined while the ones
	before it hold less than the mass asked for. The scores of a particle
	are flattened, so the position of a candidate holds its orientation in
	the quotient by the number of shifts and its shift in the remainder.
	The children of a candidate take its prior, as in RELION.
	"""
	count, orientations, shifts = scores.shape
	table = rexlib.reshape(scores, (count, orientations * shifts))
	evidence = rexlib.logsumexp(table, axes=(1,), keep_dimensions=True)
	best, position = rexlib.top_k(table, search.candidates, 1)
	probability = rexlib.exp(best - evidence)
	before = rexlib.cumulative_sum(probability, 1) - probability
	refined = rexlib.less(before, search.mass)

	orientation, shift = rexlib.divmod(position, search.shift_count)
	each_candidate = (count, search.candidates)
	shared = 1 if search.rotations is None else count
	matrices = rexlib.take_along_axis(
		rexlib.reshape(transforms, (shared, orientations, 3, 4)),
		rexlib.reshape(orientation, (*each_candidate, 1, 1)),
		1,
	)
	moves = rexlib.take_along_axis(
		rexlib.subarray(search.shifts, None),
		rexlib.reshape(shift, (*each_candidate, 1)),
		1,
	)
	prior = rexlib.take_along_axis(offset_prior, shift, 1)
	if search.orientation_prior is not None:
		prior = prior + rexlib.take_along_axis(
			search.orientation_prior, orientation, 1
		)

	rotations = search.child_rotations.shape[0]
	moves_of_child = search.child_shifts.shape[0]
	prior = rexlib.where(refined, prior, search.never)
	return Children(
		transforms=rexlib.matmul(
			search.child_rotations,
			rexlib.reshape(matrices, (*each_candidate, 1, 1, 3, 4)),
		),
		shifts=(
			rexlib.reshape(moves, (*each_candidate, 1, 1, 2))
			+ search.child_shifts
		),
		prior=rexlib.broadcast_to(
			rexlib.reshape(prior, (*each_candidate, 1, 1)),
			(*each_candidate, rotations, moves_of_child),
		),
		significant=rexlib.count_nonzero(refined, axes=(1,)),
	)


def match_fine(
	batch: Batch, children: Children, work: Alignment
) -> rexlib.Array:
	"""Get the posterior probability of every hypothesis of the fine pass.

	The result has the shape (particles, candidates, rotations, shifts)
	and adds up to 1 for each particle. A hypothesis whose prior is minus
	infinity is not scored and has a probability of 0. So has one below
	the floor, which the sums then skip: all of them together hold less
	than what the mass asked for leaves out.
	"""
	search = work.search
	scores = score(
		children.prior, batch.fine, children.transforms, children.shifts,
		batch, work,
	)
	if search.correlation:
		scores = take_best_correlation(
			scores, batch.fine, children.transforms, batch, work
		)
	posterior = rexlib.softmax(scores, axes=(1, 2, 3))
	return rexlib.where(
		rexlib.greater(posterior, search.floor), posterior, search.zero,
		out=posterior,
	)


def pick_best(
	posterior: rexlib.Array, children: Children, search: Search,
	found: Findings,
) -> None:
	"""Pick the most probable hypothesis of each particle.

	The position of a hypothesis among those of its particle holds its
	candidate, its rotation and its shift, in that order.
	"""
	count, candidates, rotations, shifts = posterior.shape
	hypotheses = candidates * rotations * shifts
	each_particle = (slice(None), None)
	_, position = rexlib.top_k(
		rexlib.reshape(posterior, (count, hypotheses)), 1, 1,
		values_out=rexlib.subarray(found.probabilities, each_particle),
	)
	rotation, shift = rexlib.divmod(position, search.child_shift_count)
	candidate = rexlib.floor_divide(rotation, search.child_rotation_count)
	rexlib.take_along_axis(
		rexlib.reshape(
			children.transforms, (count, candidates * rotations, 3, 4)
		),
		rexlib.reshape(rotation, (count, 1, 1, 1)),
		1,
		out=rexlib.subarray(found.transforms, each_particle),
	)
	rexlib.take_along_axis(
		rexlib.reshape(children.shifts, (count, candidates * shifts, 2)),
		rexlib.reshape(
			candidate * search.child_shift_count + shift, (count, 1, 1)
		),
		1,
		out=rexlib.subarray(found.shifts, each_particle),
	)
	rexlib.copy(children.significant, out=found.significant)


def insert(
	batch: Batch,
	children: Children,
	posterior: rexlib.Array,
	numerator: rexlib.Array,
	denominator: rexlib.Array,
	work: Alignment,
) -> None:
	"""Add a batch to the sums of a map, at every hypothesis.

	A particle goes in once for each hypothesis of its fine pass, weighted
	by the posterior probability of the hypothesis. A hypothesis whose
	probability is 0 adds nothing and is not read. The shells weigh one
	over their variance, twice what they weigh in a score.
	"""
	each_particle = (slice(None), None, None, None)
	weights = work.shells.insert * batch.scale2
	rexlib.em.insert_ctf_slices(
		numerator,
		denominator,
		rexlib.subarray(batch.fine.images, each_particle),
		children.transforms,
		rexlib.subarray(batch.ctf, each_particle),
		rexlib.subarray(weights, each_particle),
		work.imaging.window,
		work.imaging.optics,
		batch.fine.pixel_size,
		shifts=children.shifts,
		weights=posterior,
		numerator_out=numerator,
		denominator_out=denominator,
	)


def correlate(
	batch: Batch, children: Children, posterior: rexlib.Array,
	work: Alignment,
) -> Correlation:
	"""Correlate each particle with its projections, shell by shell.

	The sums add over the hypotheses of the fine pass of a particle,
	weighted by their posterior probabilities. A hypothesis whose
	probability is 0 adds nothing and is not read. The shells weigh the
	scale of the particle squared, as wherever its spectrum is compared.
	"""
	count, extent = len(batch), work.shells.measured.shape[0]
	each_particle = (slice(None), None, None, None)
	weights = work.shells.measured * batch.scale2
	zeros = rexlib.broadcast_to(
		work.search.zero, (count, 1, 1, 1, extent)
	)
	cross, power = rexlib.em.correlate_ctf_slices(
		zeros,
		zeros,
		rexlib.subarray(batch.fine.images, each_particle),
		work.reference.spectrum,
		children.transforms,
		children.shifts,
		rexlib.subarray(batch.ctf, each_particle),
		posterior,
		rexlib.subarray(weights, each_particle),
		work.imaging.window,
		work.imaging.optics,
		batch.fine.pixel_size,
		context=work.reference.context,
	)
	return Correlation(
		cross=rexlib.reshape(cross, (count, extent)),
		power=rexlib.reshape(power, (count, extent)),
	)


def measure(
	batch: Batch, correlation: Correlation, shells: Shells,
	sums: Accumulators, found: Findings,
) -> None:
	"""Add up what the noise, the scales and the norms are found from.

	For each frequency shell, over the particles: the power of the
	particles, their product with their projections and the power of the
	projections, which give the squared difference between the two. For
	each particle, over the shells: the same three, and the last two over
	the shells the scales are found over. The correlation comes with the
	scale of a particle in it, and the power of a particle is that of the
	particle over its scale; the host takes the scales out.
	"""
	rexlib.vecdot(correlation.cross, shells.selected, out=found.products)
	rexlib.vecdot(correlation.power, shells.selected, out=found.powers)
	rexlib.sum(correlation.cross, axes=(1,), out=found.cross)
	rexlib.sum(correlation.power, axes=(1,), out=found.projected)
	rexlib.vecdot(batch.power, shells.frequencies, out=found.image_power)
	scale2 = rexlib.reshape(batch.scale2, (len(batch),))
	for total, addend in (
		(sums.image_power, rexlib.vecmat(scale2, batch.power)),
		(sums.cross, rexlib.sum(correlation.cross, axes=(0,))),
		(sums.projected, rexlib.sum(correlation.power, axes=(0,))),
	):
		rexlib.add(total, rexlib.cast(addend, FLOAT64), out=total)


def estimate_accuracy(
	transforms: rexlib.Array, ctf: rexlib.Array, weights: rexlib.Array,
	work: Alignment, copy: rexlib.dispatch.ExecutionContext,
) -> tuple[float, float]:
	"""Estimate the smallest rotation and shift some particles tell apart.

	As RELION: a projection of the reference at the pose of a particle,
	seen through its CTF, is compared with the projections a little away,
	and the first rotation, in degrees, and shift, in pixels, that lower
	the likelihood a hundred times count for that particle.
	`match_ctf_slices` gives the squared difference of two projections,
	weighted by the noise: the score of the projection against itself minus
	its score against the other. The rotations are about each axis of the
	image, and the shifts along each.

	`transforms` has the shape (particles, 3, 4), `ctf` (particles, 4) and
	`weights` (particles, shells) or (1, shells).
	"""
	reference, imaging, search = work.reference, work.imaging, work.search
	count, fine = transforms.shape[0], work.sizes.fine
	projections = rexlib.em.extract_slices(
		reference.spectrum, transforms,
		rexlib.ones([fine // 2 + 1], FLOAT32), fine, imaging.window,
		context=reference.context,
	)
	multiply_spectrum(
		projections,
		rexlib.em.ctf_2d(ctf, fine, imaging.optics, search.pixel_size),
	)

	def find_first(
		rotations: np.ndarray, shifts: np.ndarray, ladder: np.ndarray
	) -> float:
		hypotheses = max(len(rotations), len(shifts))
		scores = rexlib.em.match_ctf_slices(
			rexlib.broadcast_to(search.zero, (count, hypotheses)),
			rexlib.subarray(projections, (slice(None), None)),
			reference.spectrum,
			rexlib.matmul(
				to_device_array(rotations, copy),
				rexlib.subarray(transforms, (slice(None), None)),
			),
			to_device_array(shifts, copy),
			rexlib.subarray(ctf, (slice(None), None)),
			rexlib.subarray(weights, (slice(None), None)),
			imaging.window,
			imaging.optics,
			search.pixel_size,
			context=reference.context,
		)
		scores = to_host_array(scores).astype(np.float64)
		apart = (scores[:, :1] - scores[:, 1:]) > ACCURACY_THRESHOLD
		apart = apart.reshape(count, -1, len(ladder))
		first = np.where(apart.any(axis=2), apart.argmax(axis=2), -1)
		return float(ladder[first].mean())

	axes = np.eye(3)[:, None, :] * np.radians(ANGLE_LADDER)[None, :, None]
	rotations = np.concatenate(
		[np.eye(3)[None], rotate_about(axes.reshape(-1, 3))]
	)
	moves = np.eye(2)[:, None, :] * SHIFT_LADDER[None, :, None]
	shrink = fine / imaging.size
	shifts = np.concatenate([np.zeros((1, 2)), moves.reshape(-1, 2) * shrink])
	return (
		find_first(rotations, np.zeros((1, 2)), ANGLE_LADDER),
		find_first(np.eye(3)[None], shifts, SHIFT_LADDER),
	)


# -- Maximization ---------------------------------------------------------

def join_halves(
	sums: list[Accumulators], shell: int, sizes: Sizes,
	copy: rexlib.dispatch.ExecutionContext,
) -> None:
	"""Give both halves the mean of their sums up to a shell of an image.

	RELION's `--low_resol_join_halves`, which keeps the two half-maps from
	drifting apart in orientation. Those shells are then not independent.
	"""
	big = sizes.volume
	last = round(shell * big / sizes.fine)
	inside = rexlib.greater(
		rexlib.em.radial_half_spectrum_3d(
			to_device_array(np.arange(big // 2 + 1) <= last, copy), big
		),
		scalar(0),
	)
	for name, half in (
		("numerator", scalar(0.5, COMPLEX64)), ("denominator", scalar(0.5))
	):
		first, second = (getattr(each, name) for each in sums)
		mean = (first + second) * half
		rexlib.where(inside, mean, first, out=first)
		rexlib.where(inside, mean, second, out=second)


def correlate_halves(
	sums: list[Accumulators], sizes: Sizes, imaging: Imaging
) -> np.ndarray:
	"""Get the Fourier shell correlation of the two halves.

	That of their numerators, as RELION takes it, for each frequency shell
	of an image: a shell of an image holds the shells of the padded
	spectrum that round to it, each counting as the sphere it is. Beyond
	the size compared it is 0.
	"""
	first, second = (each.numerator for each in sums)
	cross = rexlib.real(first) * rexlib.real(second)
	rexlib.add(
		cross, rexlib.imag(first) * rexlib.imag(second), out=cross
	)
	averages = [
		rexlib.em.half_spectrum_radial_average_3d(values) for values in (
			cross, rexlib.square(rexlib.abs(first)),
			rexlib.square(rexlib.abs(second)),
		)
	]
	big, fine = sizes.volume, sizes.fine
	padded = np.arange(big // 2 + 1)
	shell = np.floor(padded * fine / big + 0.5).astype(np.int64)
	area = np.maximum(padded, 0.5) ** 2
	cross, power, other = (
		np.bincount(
			shell, to_host_array(average).astype(np.float64) * area,
			minlength=imaging.size // 2 + 1,
		)[:imaging.size // 2 + 1]
		for average in averages
	)
	product = power * other
	correlation = np.where(
		product > 0, cross / np.sqrt(np.where(product > 0, product, 1)), 0.0
	)
	correlation[fine // 2:] = 0
	correlation[0] = 1
	return correlation


def weigh_data_against_prior(
	correlation: np.ndarray, fudge: float, joined: bool
) -> np.ndarray:
	"""Tell how much the particles weigh against the prior in each shell.

	RELION's data versus prior of two independent halves: the correlation
	over one minus it, times the fudge factor. The map of both halves has
	the correlation of a map of twice the particles.
	"""
	kept = np.maximum(correlation, LOWEST_CORRELATION)
	if joined:
		kept = np.sqrt(2 * kept / (1 + kept))
	kept = np.minimum(kept, HIGHEST_CORRELATION)
	return fudge * kept / (1 - kept)


def make_prior(
	denominator: rexlib.Array, data_vs_prior: np.ndarray, sizes: Sizes,
	copy: rexlib.dispatch.ExecutionContext,
) -> rexlib.Array:
	"""Make what the prior of a map adds to each shell of its denominator.

	The map that is most probable under Gaussian noise and a Gaussian
	prior divides by the denominator plus one over the signal, and RELION
	takes the signal as the data versus prior over the mean of the
	denominator in the shell. The first shells get no prior.
	"""
	big, fine = sizes.volume, sizes.fine
	padded = np.arange(big // 2 + 1)
	shell = np.floor(padded * fine / big + 0.5).astype(np.int64)
	inverse = 1 / data_vs_prior[np.minimum(shell, len(data_vs_prior) - 1)]
	inverse[shell < FIRST_PRIOR_SHELL] = 0
	mean = rexlib.em.half_spectrum_radial_average_3d(denominator)
	return mean * to_device_array(inverse, copy)


def divide(
	numerator: rexlib.Array, denominator: rexlib.Array,
	prior: rexlib.Array | None,
) -> rexlib.Array:
	"""Divide the numerator by the denominator plus the prior, in place.

	The divisor is at least a thousandth of its mean over the shell.
	"""
	big = numerator.shape[0]
	thousandth, zero, one = (scalar(value) for value in (1e-3, 0, 1))
	if prior is None:
		weights = rexlib.copy(denominator)
	else:
		spread = rexlib.em.radial_half_spectrum_3d(prior, big)
		weights = rexlib.add(denominator, spread, out=spread)

	# The floor is 0 where a shell holds neither data nor prior, and so is
	# the quotient.
	average = rexlib.em.half_spectrum_radial_average_3d(weights)
	floor = rexlib.em.radial_half_spectrum_3d(average * thousandth, big)
	inside = rexlib.greater(floor, zero)
	weights = rexlib.maximum(weights, floor, out=floor)
	divisor = rexlib.where(inside, weights, one)
	for part in (rexlib.real(numerator), rexlib.imag(numerator)):
		rexlib.divide(part, divisor, out=part)
		rexlib.where(inside, part, zero, out=part)
	return numerator


def reconstruct(
	numerator: rexlib.Array, denominator: rexlib.Array,
	prior: rexlib.Array | None, imaging: Imaging, sizes: Sizes,
) -> rexlib.Array:
	"""Make a map of its sums: divide, go to real space, crop, correct.

	The sums hold the frequencies of the size compared. The quotient is
	padded with zeros to those of the box of the particles before the
	transform. The numerator is overwritten.
	"""
	size, big = imaging.size, sizes.padded
	spectrum = resize_half_spectrum_3d(
		divide(numerator, denominator, prior), big
	)
	volume = rexlib.irfft3(spectrum, big)
	start = big // 2 - size // 2
	box = rexlib.subarray(volume, (slice(start, start + size),) * 3)
	return rexlib.em.correct_gridding_3d(box, imaging.window, big)


def measure_signal(reference: rexlib.Array, sizes: Sizes) -> np.ndarray:
	"""Get the mean power of a reference in each frequency shell of an image.

	Read at the shell of its padded spectrum that holds the same frequency.
	"""
	power = rexlib.square(rexlib.abs(reference))
	average = to_host_array(rexlib.em.half_spectrum_radial_average_3d(power))
	shells = np.arange(sizes.fine // 2 + 1) * sizes.volume / sizes.fine
	return np.interp(shells, np.arange(len(average)), average)


def predict_data_vs_prior(
	variance: np.ndarray, signal: np.ndarray, strength: float
) -> np.ndarray:
	"""Predict how much the particles weigh against the prior in each shell.

	RELION's guess before its first iteration: the particles over the
	variance of the noise, shared among the 2 s directions of the shell s,
	times the signal and its fudge factor. `strength` is the number of
	particles times the fudge factor. A shell the reference does not hold
	gets 0.
	"""
	directions = np.maximum(2 * np.arange(len(variance)), 1)
	held = np.zeros(len(variance))
	held[:len(signal)] = signal
	return strength * held / (variance * directions)


def find_last_shell(data_vs_prior: np.ndarray) -> int:
	"""Find the last shell the half-maps agree at, as RELION does.

	The shell before the first where the particles weigh less than the
	prior, which is a correlation of a half for a fudge factor of 1. When
	the particles weigh more again more than 3 shells further, the last
	shell where they do.
	"""
	below = np.flatnonzero(data_vs_prior[1:] < 1)
	shell = int(below[0]) if len(below) > 0 else len(data_vs_prior) - 1
	above = np.flatnonzero(data_vs_prior > 1)
	if len(above) > 0 and above[-1] > shell + 3:
		shell = int(above[-1])
	return max(shell, FIRST_PRIOR_SHELL)


# -- Stages ---------------------------------------------------------------

@dataclasses.dataclass(eq=False)
class Batch:
	"""Particles on the device, and what is made of them.

	`rows` tells which particles of the pass they are. `origins` are in
	pixels of the size compared, `matrices` hold the pose each particle
	comes with, `scale` the scale of its group and `factor` what its image
	is multiplied by. `spectra` are their half spectra, as the last stage
	reads them, and `fine` and `coarse` what the two passes compare.
	`power` is the power of each particle in every shell of the whole
	image and `scale2` the scale squared.

	A batch is kept until the device is done with it. Memory given back
	earlier would be reused by the copy of a later batch, which would then
	wait for this one.
	"""

	rows: slice
	images: rexlib.Array
	origins: rexlib.Array
	ctf: rexlib.Array
	matrices: rexlib.Array
	scale: rexlib.Array
	factor: rexlib.Array
	spectra: rexlib.Array | None = None
	fine: Spectra | None = None
	coarse: Spectra | None = None
	power: rexlib.Array | None = None
	scale2: rexlib.Array | None = None

	def __len__(self) -> int:
		"""Count the particles."""
		return self.images.shape[0]

	def wait(self) -> None:
		"""Wait until the last use of the spectra of the batch."""
		rexlib.wait(self.spectra)


def read_batches(
	run: Run, order: np.ndarray, columns: dict[str, np.ndarray]
) -> vitrio.data.DataLoader:
	"""Read some particles in batches, in an order, ahead of their use.

	A batch holds the images of its particles and a row of each column.
	"""
	arguments = run.arguments
	dataset = vitrio.data.Dataset({
		"image": run.images.subset(order),
		**{name: values.astype(REAL) for name, values in columns.items()},
	})
	return vitrio.data.DataLoader(
		dataset,
		batch_size=arguments.batch_size,
		loader=vio.loader(
			cache=run.stacks,
			executor=vio.ThreadPoolExecutor(arguments.io_threads),
		),
		prefetch=arguments.prefetch,
		allocator=make_staging_allocator(run.copy),
	)


def upload(
	batches: Iterable[dict[str, rexlib.Array]],
	size: int,
	copy: rexlib.dispatch.ExecutionContext,
) -> Iterator[Batch]:
	"""Start copying each batch to the device."""
	start = 0
	for batch in batches:
		count = len(batch["image"])
		images = rexlib.reshape(batch["image"], [count, size, size])
		yield Batch(
			slice(start, start + count),
			rexlib.to_device(images, copy),
			rexlib.to_device(batch["origin"], copy),
			rexlib.to_device(batch["ctf"], copy),
			rexlib.to_device(batch["matrix"], copy),
			rexlib.to_device(batch["scale"], copy),
			rexlib.to_device(batch["factor"], copy),
		)
		start += count


def align(
	batches: Iterable[Batch], work: Alignment, sums: Accumulators,
	findings: Findings,
) -> Iterator[Batch]:
	"""Start aligning each batch and adding it to the sums of its half."""
	for batch in batches:
		found = findings.rows(batch.rows)
		transform(batch, work)
		scores, offset_prior, transforms = match_coarse(batch, work)
		children = refine_candidates(
			scores, offset_prior, transforms, work.search
		)
		posterior = match_fine(batch, children, work)
		pick_best(posterior, children, work.search, found)
		insert(
			batch, children, posterior, sums.numerator, sums.denominator,
			work,
		)
		if not work.search.correlation:
			correlation = correlate(batch, children, posterior, work)
			measure(batch, correlation, work.shells, sums, found)
		yield batch


def add_powers(
	batches: Iterable[Batch], masks: Masks, power: rexlib.Array,
	total: rexlib.Array,
) -> Iterator[Batch]:
	"""Start adding the power of each batch per shell, and its spectra."""
	for batch in batches:
		batch.spectra = rexlib.rfft2(batch.images * masks.image)
		shells = rexlib.em.half_spectrum_radial_average_2d(
			rexlib.square(rexlib.abs(batch.spectra))
		)
		rexlib.add(power, rexlib.sum(shells, axes=(0,)), out=power)
		rexlib.add(total, rexlib.sum(batch.spectra, axes=(0,)), out=total)
		yield batch


def keep_in_flight(batches: Iterable[Batch], count: int) -> Iterator[Batch]:
	"""Yield the batches in order, with `count` more already drawn.

	Drawing a batch is what starts its work. So while one is waited for,
	the next ones are under way.
	"""
	window: deque[Batch] = deque()
	for batch in batches:
		window.append(batch)
		if len(window) > count:
			yield window.popleft()
	while window:
		yield window.popleft()


def complete(
	batches: Iterable[Batch], in_flight: int, total: int, description: str
) -> None:
	"""Draw every batch through the stages, and wait for each in turn.

	No batch is left when it returns, so the memory of the device is free
	for what follows.
	"""
	with tqdm(total=total, unit="particle", desc=description) as progress:
		for batch in keep_in_flight(batches, in_flight):
			batch.wait()
			progress.update(len(batch))


# -- Iteration ------------------------------------------------------------

@dataclasses.dataclass(frozen=True)
class Run:
	"""What every iteration takes of the command line and the files."""

	particles: pd.DataFrame
	imaging: Imaging
	groups: Groups
	halves: np.ndarray
	ctf: np.ndarray
	images: vitrio.data.ImageSource
	stacks: int
	masks: Masks
	arguments: argparse.Namespace
	copy: rexlib.dispatch.ExecutionContext


def make_imaging(particles, optics, arguments: argparse.Namespace) -> Imaging:
	"""Gather what the particles share, from the optics group of the first."""
	group = optics.loc[particles["rlnOpticsGroup"].iloc[0]]
	size = int(group["rlnImageSize"])
	pixel_size = float(group["rlnImagePixelSize"])
	if size % 2 != 0:
		raise SystemExit(f"the box of the particles, {size} px, is not even")
	diameter = arguments.particle_diameter
	if diameter is None:
		diameter = (size - 2 * MASK_EDGE) * pixel_size
	return Imaging(
		size=size,
		pixel_size=pixel_size,
		optics=rexlib.em.CtfOptics(
			float(group["rlnVoltage"]),
			float(group["rlnSphericalAberration"]),
			float(group["rlnAmplitudeContrast"]),
		),
		window=make_window(arguments.window),
		diameter=diameter,
	)


def make_sums(sizes: Sizes, size: int) -> Accumulators:
	"""Make the sums of a half on the device, all of them 0."""
	big = sizes.volume
	shape = [big, big, big // 2 + 1]
	return Accumulators(
		numerator=rexlib.zeros(shape, COMPLEX64),
		denominator=rexlib.zeros(shape, FLOAT32),
		image_power=rexlib.zeros([size // 2 + 1], FLOAT64),
		cross=rexlib.zeros([sizes.fine // 2 + 1], FLOAT64),
		projected=rexlib.zeros([sizes.fine // 2 + 1], FLOAT64),
	)


def make_findings(count: int) -> Findings:
	"""Make the rows of the particles on the device, not yet written."""
	return Findings(
		transforms=rexlib.empty([count, 3, 4], FLOAT32),
		shifts=rexlib.empty([count, 2], FLOAT32),
		probabilities=rexlib.empty([count], FLOAT32),
		significant=rexlib.empty([count], INT64),
		products=rexlib.zeros([count], FLOAT32),
		powers=rexlib.zeros([count], FLOAT32),
		cross=rexlib.zeros([count], FLOAT32),
		projected=rexlib.zeros([count], FLOAT32),
		image_power=rexlib.zeros([count], FLOAT32),
	)


def estimate_noise(run: Run) -> np.ndarray:
	"""Estimate the variance of the noise from the particles alone.

	RELION's first estimate, from the first particles: the mean over them
	of the power of each shell, minus the power of their mean. The
	particles are masked and taken as they are read, not centred. What
	they hold of the signal beyond their mean counts as noise.
	"""
	count = min(len(run.particles), NOISE_PARTICLES)
	size, order = run.imaging.size, np.arange(count)
	batches = read_batches(
		run, order, make_columns(run, order, None, None, 1.0)
	)
	power = rexlib.zeros([size // 2 + 1], FLOAT32)
	total = rexlib.zeros([size, size // 2 + 1], COMPLEX64)
	complete(
		add_powers(upload(batches, size, run.copy), run.masks, power, total),
		run.arguments.in_flight, count, "Estimating noise",
	)
	mean = rexlib.square(rexlib.abs(total)) * scalar(1 / count**2)
	of_mean = rexlib.em.half_spectrum_radial_average_2d(mean)
	variance = (
		to_host_array(power).astype(np.float64) / count
		- to_host_array(of_mean)
	)
	return replace_negatives(variance)


def make_columns(
	run: Run, order: np.ndarray, poses: Poses | None, half: Half | None,
	shrink: float, norm_average: float = 1.0,
) -> dict[str, np.ndarray]:
	"""Gather what a pass uploads beside the images, in the order it reads.

	The origin of each particle, in pixels of the size compared, its CTF
	parameters, the matrix of its pose, the scale of its group and what its
	image is multiplied by: the mean norm over its norm, over the scale.
	"""
	count = len(order)
	scale = np.ones(count) if half is None else half.scales[
		run.groups.index[order]
	]
	matrices = np.zeros((count, 3, 4))
	factor = 1 / scale
	origins = np.zeros((count, 2))
	if poses is not None:
		matrices[:, :, :3] = poses.matrices[order]
		factor = norm_average / poses.norms[order] / scale
		origins = poses.origins[order] * shrink
	return {
		"origin": origins,
		"ctf": run.ctf[order],
		"matrix": matrices,
		"scale": scale[:, None],
		"factor": factor[:, None],
	}


def update_sampling(state: State) -> None:
	"""Make the search finer once nothing else changes, as RELION does.

	When neither the resolution nor the poses changed in the last
	iteration: the search is fine enough if its step is below three
	quarters of the rotation the data tell apart. Otherwise the step of the
	orientations halves, and the shifts take a step from the shift the
	data tell apart and a range from how far the origins still move.
	"""
	if state.without_gain < 1 or state.without_change < 1:
		return
	sampling = state.sampling
	rotation, shift = state.accuracy
	if sampling.step / 2 < 0.75 * rotation:
		state.fine_enough = True
		return
	state.fine_enough = False
	step = 2 * min(1.5, 0.75 * shift)
	reach = min(1.3 * sampling.offset_range, 5 * state.changes[1])
	reach = max(reach, 1.5 * step)
	if reach > 4 * step:
		reach /= 2
	if reach > 4 * step:
		step = reach / 4
	sampling.order += 1
	if step <= sampling.offset_step:
		sampling.offset_step, sampling.offset_range = step, reach
	state.without_gain = state.without_change = 0
	state.smallest_changes = (UNMEASURED_CHANGE, UNMEASURED_CHANGE)


def measure_changes(
	state: State, before: Poses, after: Poses
) -> None:
	"""Tell how far the poses moved in an iteration, and whether they stopped.

	The change of the orientations is the mean angle between the rows of
	the matrices before and after, in degrees, and that of the origins
	their root mean square distance, in pixels. As RELION, an iteration is
	without change when each is below a fraction of the step of the fine
	pass or no smaller than the smallest seen.
	"""
	cosine = (before.matrices * after.matrices).sum(axis=2)
	angle = float(np.degrees(np.arccos(np.clip(cosine, -1, 1))).mean())
	moved = after.origins - before.origins
	distance = float(np.sqrt((moved**2).sum() / (2 * len(moved))))
	sampling = state.sampling
	steps = (sampling.step / 2, sampling.offset_step / 2)
	still = all(
		change / step < STILL_FRACTION or 1.03 * change >= smallest
		for change, step, smallest in zip(
			(angle, distance), steps, state.smallest_changes, strict=True
		)
	)
	state.without_change = state.without_change + 1 if still else 0
	state.changes = (angle, distance)
	state.smallest_changes = (
		min(angle, state.smallest_changes[0]),
		min(distance, state.smallest_changes[1]),
	)


def update_shells_ahead(state: State) -> None:
	"""Tell how far beyond the resolution the next iteration compares.

	As RELION: at least as many shells as lie between the correlations of
	0.5 and 0.143, plus 5. Once the halves correlate above 0.2 at the limit
	of the size compared, the next iterations leap further.
	"""
	correlation, fine = state.correlation, state.sizes.fine

	def first_below(threshold: float) -> int:
		below = np.flatnonzero(correlation[1:] < threshold)
		return int(below[0]) + 1 if len(below) > 0 else len(correlation)

	state.shells_ahead = max(
		state.shells_ahead, first_below(0.143) - first_below(0.5) + 5
	)
	if correlation[max(fine // 2 - 2, 0)] > CORRELATED_AT_LIMIT:
		state.correlated_at_limit = True


def estimate_scales(
	products: np.ndarray, powers: np.ndarray, groups: Groups,
	members: np.ndarray,
) -> np.ndarray:
	"""Estimate the scale of each group of particles against a reference.

	The scale that brings the projections closest to the particles of a
	group is the sum of their products over the power of the projections.
	As RELION, a scale is kept within 5 times the median, and the scales
	are divided by their mean over the particles. A group without
	particles in the half has a scale of 1.
	"""
	index = groups.index[members]
	count = len(groups.names)
	product = np.bincount(index, products, minlength=count)
	power = np.bincount(index, powers, minlength=count)
	sizes = np.bincount(index, minlength=count)
	measured = power > 0
	scales = np.where(measured, product / np.where(measured, power, 1), 1.0)
	median = np.sort(scales)[len(scales) // 2]
	scales = np.clip(scales, median / WIDEST_SCALE, median * WIDEST_SCALE)
	return scales * sizes.sum() / (sizes * scales).sum()


def expect(
	run: Run, state: State, poses: Poses, volumes: list[rexlib.Array],
	iteration: int, correlation: bool,
) -> tuple[list[Accumulators], list[np.ndarray], list[Findings], Search]:
	"""Align the particles of each half to its map, and add them to its sums.

	Returns the sums and the findings of each half, on the device, with the
	particles of each in the order they were read. A reference is gone
	before the next is made.

	With the first reference of the iteration, and before any particle,
	the accuracy of the poses is estimated and the search made finer if it
	has to be. A local search reads the particles in the order of their
	viewing directions: a batch then extracts slices that lie close in the
	reference and inserts into one neighbourhood of the sums, which stay in
	the caches. A global search extracts the same slices for every batch,
	and reads the particles in the order of the file.
	"""
	imaging, arguments, copy = run.imaging, run.arguments, run.copy
	shrink = state.sizes.fine / imaging.size
	sums, orders, findings, search = [], [], [], None
	for index, half in enumerate(state.halves):
		members = np.flatnonzero(run.halves == index)
		reference = make_reference(volumes[index], imaging, state.sizes)
		if index == 0:
			search = prepare_search(
				run, state, poses, reference, members, iteration, correlation
			)
		if state.sampling.local:
			members = members[order_by_direction(
				poses.matrices[members], arguments.batch_size
			)]
		shells = make_shells(half, state, imaging, correlation, copy)
		columns = make_columns(
			run, members, poses, half, shrink, state.norm_average
		)
		batches = read_batches(run, members, columns)
		sums.append(make_sums(state.sizes, imaging.size))
		findings.append(make_findings(len(members)))
		orders.append(members)
		work = Alignment(
			reference, run.masks, shells, search, state.sizes, imaging
		)
		aligned = align(
			upload(batches, imaging.size, copy), work, sums[-1],
			findings[-1],
		)
		complete(
			aligned, arguments.in_flight, len(members),
			f"Iteration {iteration}, half {index + 1}",
		)
	return sums, orders, findings, search


def prepare_search(
	run: Run, state: State, poses: Poses, reference: Reference,
	members: np.ndarray, iteration: int, correlation: bool,
) -> Search:
	"""Estimate the accuracy, update the search and make its tables."""
	imaging, arguments, copy = run.imaging, run.arguments, run.copy
	half = state.halves[0]
	if not correlation:
		sample = members[:ACCURACY_PARTICLES]
		columns = make_columns(run, sample, poses, half, 1.0)
		shells = make_shells(half, state, imaging, False, copy)
		probe = Alignment(
			reference, run.masks, shells,
			make_search(state, imaging, arguments, False, copy),
			state.sizes, imaging,
		)
		scale = to_device_array(columns["scale"], copy)
		state.accuracy = estimate_accuracy(
			to_device_array(columns["matrix"], copy),
			to_device_array(columns["ctf"], copy),
			shells.fine * rexlib.square(scale),
			probe, copy,
		)
	if iteration > 1:
		update_sampling(state)
	state.sizes = dataclasses.replace(
		state.sizes,
		coarse=choose_coarse_size(state.sampling, imaging, state.sizes.fine),
	)
	return make_search(state, imaging, arguments, correlation, copy)


def read_findings(
	run: Run, state: State, poses: Poses, orders: list[np.ndarray],
	findings: list[Findings], sums: list[Accumulators], correlation: bool,
) -> Poses:
	"""Read what an iteration found, and update the model of each half.

	A particle is moved by its origin first, so its new origin is the old
	one minus the shift found. The variance of the noise in a shell is the
	mean of the squared differences over the particles and the frequencies
	of the shell, and beyond the shells compared the power of the
	particles. The norm of a particle is the root of its squared difference
	over the pixels, as RELION's, times the norm it came with over the mean
	one.
	"""
	imaging = run.imaging
	size, fine = imaging.size, state.sizes.fine
	shrink = fine / size
	frequencies = count_frequencies(size)
	after = Poses(*(
		getattr(poses, field.name).copy()
		for field in dataclasses.fields(poses)
	))
	for half, members, found, total in zip(
		state.halves, orders, findings, sums, strict=True
	):
		after.matrices[members] = to_host_array(found.transforms)[:, :, :3]
		after.origins[members] -= to_host_array(found.shifts) / shrink
		after.probabilities[members] = to_host_array(found.probabilities)
		after.significant[members] = to_host_array(found.significant)
		if correlation:
			continue

		scale = half.scales[run.groups.index[members]]
		residual = to_host_array(total.image_power) * frequencies
		residual[:fine // 2 + 1] += (
			to_host_array(total.projected) - 2 * to_host_array(total.cross)
		)
		half.variance = replace_negatives(
			residual / (len(members) * frequencies)
		)
		half.scales = estimate_scales(
			to_host_array(found.products) / scale,
			to_host_array(found.powers) / scale**2,
			run.groups, members,
		)
		difference = (
			to_host_array(found.image_power).astype(np.float64) * scale**2
			- 2 * to_host_array(found.cross) + to_host_array(found.projected)
		)
		after.norms[members] = (
			poses.norms[members] / state.norm_average
			* np.sqrt(np.maximum(difference, 0)) / size**2
		)

	state.probability = float(after.probabilities.mean())
	if not correlation:
		state.norm_average = float(after.norms.mean())
	variance = (after.origins**2).sum() / (2 * len(after.origins))
	state.sigma_offset = math.sqrt(max(
		variance, SMALLEST_SIGMA2_OFFSET / imaging.pixel_size**2
	))
	return after


def maximize(
	run: Run, state: State, sums: list[Accumulators], last: bool,
	output: Path,
) -> list[rexlib.Array]:
	"""Make the next maps of the sums of the two halves.

	The halves are joined at low resolution, their correlation gives the
	resolution and the prior, and each half-map is the quotient of its
	sums, masked. The last iteration writes each half-map without prior,
	then adds the sums of the two halves into one map, whose prior is that
	of a map of all the particles.
	"""
	imaging, arguments, copy = run.imaging, run.arguments, run.copy
	sizes, size = state.sizes, imaging.size
	if arguments.low_resol_join_halves > 0 and not last:
		resolved = resolution_of(state.shell, imaging)
		period = max(arguments.low_resol_join_halves, resolved)
		join_halves(
			sums, math.ceil(size * imaging.pixel_size / period), sizes, copy
		)
	state.correlation = correlate_halves(sums, sizes, imaging)
	state.data_vs_prior = weigh_data_against_prior(
		state.correlation, arguments.tau2_fudge, last
	)
	update_shells_ahead(state)

	if last:
		numerator = sums[0].numerator + sums[1].numerator
		denominator = sums[0].denominator + sums[1].denominator
		for index, half in enumerate(sums):
			volume = reconstruct(
				half.numerator, half.denominator, None, imaging, sizes
			)
			vio.write_single(
				to_host_array(volume),
				f"{output}_half{index + 1}_class001_unfil.mrc",
			)
		prior = make_prior(denominator, state.data_vs_prior, sizes, copy)
		return [reconstruct(numerator, denominator, prior, imaging, sizes)]

	volumes = []
	for half in sums:
		prior = make_prior(half.denominator, state.data_vs_prior, sizes, copy)
		volume = reconstruct(
			half.numerator, half.denominator, prior, imaging, sizes
		)
		volumes.append(rexlib.multiply(volume, run.masks.volume, out=volume))
	return volumes


def update_resolution(state: State) -> None:
	"""Find the resolution of the new maps, and whether it still improves."""
	shell = find_last_shell(state.data_vs_prior)
	state.without_gain = state.without_gain + 1 if shell <= state.shell else 0
	state.shell = shell


def report(state: State, imaging: Imaging, iteration: int) -> None:
	"""Print what an iteration found."""
	sampling = state.sampling
	print(
		f"Iteration {iteration}: {resolution_of(state.shell, imaging):.2f} A, "
		f"compared at {state.sizes.fine} px ({state.sizes.coarse} px "
		f"coarse), {'local' if sampling.local else 'global'} search of "
		f"{sampling.step / 2:.3g} degrees and "
		f"{sampling.offset_step / 2:.3g} px within "
		f"{sampling.offset_range:.3g} px; poses moved "
		f"{state.changes[0]:.3g} degrees and {state.changes[1]:.3g} px, "
		f"accurate to {state.accuracy[0]:.3g} degrees and "
		f"{state.accuracy[1]:.3g} px; mean best probability "
		f"{state.probability:.3g}"
	)


def write_iteration(
	run: Run, state: State, poses: Poses, volumes: list[rexlib.Array],
	optics, prefix: str,
) -> None:
	"""Write the files of an iteration, named as RELION names them."""
	imaging, groups = run.imaging, run.groups
	fudge = run.arguments.tau2_fudge
	write_particles(
		run.particles, optics, poses, run.halves, groups, imaging.pixel_size,
		Path(f"{prefix}_data.star"),
	)
	write_sampling(state.sampling, Path(f"{prefix}_sampling.star"))
	if len(volumes) == 1:
		vio.write_single(to_host_array(volumes[0]), f"{prefix}_class001.mrc")
		write_model(
			state, None, imaging, groups, fudge, Path(f"{prefix}_model.star")
		)
		return
	for index, (half, volume) in enumerate(
		zip(state.halves, volumes, strict=True)
	):
		name = f"{prefix}_half{index + 1}"
		vio.write_single(to_host_array(volume), f"{name}_class001.mrc")
		write_model(
			state, half, imaging, groups, fudge, Path(f"{name}_model.star")
		)


def start(
	run: Run, generator: np.random.Generator
) -> tuple[State, list[rexlib.Array]]:
	"""Make the state and the maps the first iteration starts from.

	Both halves start from the reference filtered to `--ini-high`, which
	is the resolution of the first iteration, and from the noise spectrum
	of the first particles. How much the particles weigh against the prior
	is RELION's guess from the power of the reference.
	"""
	imaging, arguments = run.imaging, run.arguments
	size = imaging.size
	shell = max(
		round(size * imaging.pixel_size / arguments.ini_high),
		FIRST_PRIOR_SHELL,
	)
	volume = low_pass(
		read_reference(arguments.reference, imaging, run.copy), shell,
		run.copy,
	)
	rexlib.multiply(volume, run.masks.volume, out=volume)
	variance = estimate_noise(run)
	groups = len(run.groups.names)
	state = State(
		sampling=Sampling(
			order=arguments.healpix_order,
			offset_range=arguments.offset_range,
			offset_step=arguments.offset_step,
			local_order=arguments.local_healpix_order,
			perturbation=generator.uniform(
				-LARGEST_PERTURBATION, LARGEST_PERTURBATION
			),
		),
		halves=[Half(variance.copy(), np.ones(groups)) for _ in range(2)],
		sizes=Sizes(size, size, 0, 0),
		shell=shell,
		correlation=np.zeros(size // 2 + 1),
		data_vs_prior=np.zeros(size // 2 + 1),
		sigma_offset=FIRST_SIGMA_OFFSET / imaging.pixel_size,
	)
	state.sizes = choose_sizes(state, imaging, arguments.pad, False)
	reference = make_reference(volume, imaging, state.sizes)
	state.data_vs_prior = predict_data_vs_prior(
		variance, measure_signal(reference.spectrum, state.sizes),
		len(run.particles) * arguments.tau2_fudge,
	)
	return state, [volume, volume]


def refine(run: Run, optics, generator: np.random.Generator) -> None:
	"""Iterate until the search is finer than the data tell apart.

	As RELION, the iteration after nothing changes any more is the last
	one: it compares every frequency and joins the halves.
	"""
	imaging, arguments = run.imaging, run.arguments
	output = arguments.output
	output.parent.mkdir(parents=True, exist_ok=True)
	poses = read_poses(run.particles, imaging.pixel_size)
	state, volumes = start(run, generator)
	for iteration in range(1, arguments.max_iterations + 1):
		last = (
			state.fine_enough and state.without_gain >= 1
			and state.without_change >= 1
		)
		correlation = arguments.firstiter_cc and iteration == 1
		state.sizes = choose_sizes(state, imaging, arguments.pad, last)
		state.sampling.perturbation = generator.uniform(
			-LARGEST_PERTURBATION, LARGEST_PERTURBATION
		)
		sums, orders, findings, _ = expect(
			run, state, poses, volumes, iteration, correlation
		)
		volumes = maximize(run, state, sums, last, output)
		after = read_findings(
			run, state, poses, orders, findings, sums, correlation
		)
		measure_changes(state, poses, after)
		poses = after
		del sums, findings

		if correlation:
			shell = state.shell
			volumes = [
				low_pass(volume, shell, run.copy) for volume in volumes
			]
			state.data_vs_prior *= make_low_pass(imaging.size, shell) ** 2
		else:
			update_resolution(state)
		report(state, imaging, iteration)
		prefix = f"{output}" if last else f"{output}_it{iteration:03d}"
		write_iteration(run, state, poses, volumes, optics, prefix)
		if last:
			print(f"Converged: map written to {prefix}_class001.mrc")
			return
	print(f"Stopped after {arguments.max_iterations} iterations")


def main() -> None:
	"""Run the refinement the command line names."""
	arguments = parse_arguments()
	particles, optics = read_particles(arguments.star, arguments.limit)
	imaging = make_imaging(particles, optics, arguments)
	root = arguments.star.parent if arguments.root is None else arguments.root
	generator = np.random.default_rng(arguments.seed)
	names = particles["rlnImageName"]

	begin = time.perf_counter()
	with open_device(arguments) as compute:
		copy = make_copy_context(compute)
		run = Run(
			particles=particles,
			imaging=imaging,
			groups=find_groups(particles),
			halves=assign_halves(particles, generator),
			ctf=make_ctf(particles),
			images=locate_images(names, root, imaging.size),
			stacks=names.str.partition("@")[2].nunique(),
			masks=make_masks(imaging, copy),
			arguments=arguments,
			copy=copy,
		)
		print(
			f"{len(particles)} particles of {imaging.size} px at "
			f"{imaging.pixel_size} A, in {len(run.groups.names)} groups"
		)
		refine(run, optics, generator)
	print(f"Refined in {time.perf_counter() - begin:.1f} s")


if __name__ == "__main__":
	main()
