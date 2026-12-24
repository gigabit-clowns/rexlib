#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only

"""Make a first map of the particles of a STAR file, as RELION's InitialModel.

A 3D reconstruction without a reference, with rexlib: stochastic gradient
descent on mini-batches of particles, with the adaptive moments of RELION's
VDAM. The map starts as random blobs at low resolution. Every iteration
aligns a few particles to it, in a global search, and moves the map a step
toward what they add up to. The mini-batches grow and the steps shrink along
the run.

The particles are read in one random order, again and again, so a
mini-batch is the next particles of that order. What is known of every
particle stays on the device, a row for each in that order, and a batch
reads and writes its rows there.

Before every iteration, on the host, from what the last one found:

1. The resolution gives the size the particles are compared at and the
	smaller size of the coarse pass. Everything on the device has those
	sizes: the particles are cropped in Fourier space, and so are the map,
	its moments and the sums of the mini-batch.
2. The orientations and shifts of the search are made as tables: a HEALPix
	grid of viewing directions times the in-plane angles, and a grid of
	shifts.

For every batch of particles of the mini-batch, on the device and nowhere
else:

3. The particles are masked, taken to Fourier space with `rexlib.rfft2`,
	cropped with `rexlib.em.resize_half_spectrum_2d` and centred with
	`rexlib.em.translate_half_spectrum_2d`.
4. `rexlib.em.match_ctf_slices` scores every particle at every orientation
	and shift of the coarse pass, on top of the prior of the shifts.
5. `rexlib.logsumexp`, `rexlib.top_k` and `rexlib.cumulative_sum` keep the
	hypotheses that hold nearly all the posterior probability of each
	particle, and `rexlib.take_along_axis` gathers them.
6. `rexlib.matmul` refines each into 8 orientations, with 4 shifts, which
	`rexlib.em.match_ctf_slices` scores at the size of the iteration and
	`rexlib.softmax` turns into posterior probabilities.
7. `rexlib.em.insert_ctf_slices` adds the particle to the sums of its half
	of the mini-batch at each hypothesis, weighted by its probability, and
	`rexlib.em.correlate_ctf_slices` gives what the noise spectrum is found
	from.

After the batches, still on the device:

8. The sums of each half, less what the map already explains, are a step
	toward the map of its particles. The steps go into the first moment of
	each half and their difference into the second, and the map moves
	along the moments by what the two halves agree on in each frequency
	shell. `rexlib.irfft3` takes it to real space to be masked.

Only then the host reads a few sums back, for the noise spectrum, the width
of the prior of the shifts and the resolution of the next iteration.

It runs on any device. The particles stream through three stages, each
batch of them under way while the batches before it are in the next stages:
`read_epochs` reads them on vitrio's thread pool, also while the map is
updated, `upload` copies them to the device on a queue of its own, and
`align` does steps 3 to 7. The last two only enqueue work. `complete` draws
the batches of a mini-batch through the stages and waits for the one
`--in-flight` places behind the newest, which is all that holds the host
back.

	python ab_initio.py particles.star InitialModel/run

The STAR file holds an optics and a particles table. Image names are
relative to `--root`, the directory of the STAR file unless given.
"""

from __future__ import annotations

import argparse
import dataclasses
import itertools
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
LOWEST_SHELL = 5
UNDEFINED_RESOLUTION = 999.0
MASK_EDGE = 5.0
FILTER_EDGE = 2.0
FIRST_RESOLUTION = 0.07
FIRST_SIGMA_OFFSET = 10.0
SMALLEST_SIGMA2_OFFSET = 2.0
SHELLS_AHEAD = 10
LARGEST_PERTURBATION = 0.5
UNMEASURED_CHANGE = 999.0
FIRST_PHASE = 0.3
LAST_PHASE = 0.2
FIRST_RATE = 0.9
LAST_RATE = 0.5
FIRST_SUBSET = (0.005, 200, 5000)
LAST_SUBSET = (0.1, 1000, 50000)
FIRST_MOMENT_DECAY = 0.9
SECOND_MOMENT_DECAY = 0.999
MODEL_DECAY = 0.9
BLOBS = 40
TINY = 1e-12


def parse_arguments() -> argparse.Namespace:
	"""Parse the command line."""
	parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
	parser.add_argument(
		"star", type=Path, help="RELION STAR file of the particles"
	)
	parser.add_argument(
		"output", type=Path,
		help="prefix of the files written, as 'InitialModel/run'"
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
		"-i", "--iterations", type=int, default=200,
		help="mini-batches the map is updated with (default: %(default)s)"
	)
	parser.add_argument(
		"--ini-subset", type=int, default=None,
		help="particles of a mini-batch in the first iterations (default: "
		"half a percent of the particles, between 200 and 5000)"
	)
	parser.add_argument(
		"--fin-subset", type=int, default=None,
		help="particles of a mini-batch in the last iterations (default: a "
		"tenth of the particles, between 1000 and 50000)"
	)
	parser.add_argument(
		"--healpix-order", type=int, default=1,
		help="HEALPix order of the first grid of orientations, whose step is "
		"60 degrees over two to the order (default: %(default)s)"
	)
	parser.add_argument(
		"--finest-healpix-order", type=int, default=3,
		help="HEALPix order the grid of orientations is refined up to "
		"(default: %(default)s)"
	)
	parser.add_argument(
		"-s", "--offset-step", type=float, default=2.0,
		help="first step between shifts, in pixels (default: %(default)s)"
	)
	parser.add_argument(
		"-r", "--offset-range", type=float, default=6.0,
		help="first largest shift from the origin of a particle, in pixels "
		"(default: %(default)s)"
	)
	parser.add_argument(
		"-k", "--candidates", type=int, default=100,
		help="hypotheses of the coarse pass refined for each particle, at "
		"most (default: %(default)s)"
	)
	parser.add_argument(
		"-m", "--mass", type=float, default=0.999,
		help="posterior probability the hypotheses kept for a particle hold "
		"(default: %(default)s)"
	)
	parser.add_argument(
		"-t", "--tau2-fudge", type=float, default=4.0,
		help="factor on the signal the run ends with, RELION's T "
		"(default: %(default)s)"
	)
	parser.add_argument(
		"--particle-diameter", type=float, default=None,
		help="diameter of the masks of the particles and of the map, in "
		"angstroms (default: the box less the edges of the mask)"
	)
	parser.add_argument(
		"--write-every", type=int, default=10,
		help="iterations between the files written, and between the updates "
		"of the search (default: %(default)s)"
	)
	parser.add_argument(
		"--pad", type=float, default=1.0,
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
		help="seed of the order of the particles, of the first map and of "
		"the perturbations of the search (default: drawn)"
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
	if arguments.iterations < 1 or arguments.write_every < 1:
		parser.error("--iterations and --write-every are at least 1")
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
	run: Run, optics, table: Table, output: Path
) -> None:
	"""Write the particles with what was last found for them.

	The rows of the table are in the order the particles are read in. A
	particle no mini-batch held yet has angles of 0.
	"""
	order, pixel_size = run.order, run.imaging.pixel_size
	count = len(order)
	matrices = np.zeros((count, 3, 3))
	matrices[order] = to_host_array(table.transforms)[:, :, :3]
	origins = np.zeros((count, 2))
	origins[order] = to_host_array(table.origins)
	rot, tilt, psi = euler_angles(matrices)
	particles = run.particles.copy()
	particles["rlnAngleRot"] = rot
	particles["rlnAngleTilt"] = tilt
	particles["rlnAnglePsi"] = psi
	columns = origin_columns(particles)
	unit = pixel_size if columns[0].endswith("Angst") else 1.0
	particles[columns[0]] = origins[:, 0] * unit
	particles[columns[1]] = origins[:, 1] * unit
	particles["rlnClassNumber"] = 1
	for name, values in (
		("rlnMaxValueProbDistribution", table.probabilities),
		("rlnNrOfSignificantSamples", table.significant),
	):
		column = np.zeros(count, dtype=np.asarray(to_host_array(values)).dtype)
		column[order] = to_host_array(values)
		particles[name] = column
	starfile.write(
		{"optics": optics.reset_index(), "particles": particles}, output,
		overwrite=True,
	)


def write_model(
	state: State, imaging: Imaging, fudge: float, output: Path
) -> None:
	"""Write the model of an iteration in the tables of RELION.

	RELION holds the variance of each of the two components of a frequency
	of a transform divided by the number of pixels, which is the mean
	squared amplitude here over twice the fourth power of the size.
	"""
	size, pixel_size = imaging.size, imaging.pixel_size
	shells = np.arange(size // 2 + 1)
	frequency = shells / (size * pixel_size)
	with np.errstate(divide="ignore"):
		period = np.where(shells > 0, 1 / frequency, UNDEFINED_RESOLUTION)
	general = {
		"rlnReferenceDimensionality": 3,
		"rlnDataDimensionality": 2,
		"rlnOriginalImageSize": size,
		"rlnCurrentResolution": resolution_of(state.shell, imaging),
		"rlnCurrentImageSize": state.sizes.fine,
		"rlnPaddingFactor": state.sizes.volume / state.sizes.fine,
		"rlnPixelSize": pixel_size,
		"rlnNrClasses": 1,
		"rlnTau2FudgeFactor": fudge,
		"rlnSigmaOffsetsAngst": state.sigma_offset * pixel_size,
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
	})
	noise = pd.DataFrame({
		"rlnSpectralIndex": shells,
		"rlnResolution": frequency,
		"rlnSigma2Noise": state.variance / (2 * size**4),
	})
	starfile.write(
		{
			"model_general": general,
			"model_classes": classes,
			"model_class_1": signal,
			"model_optics_group_1": noise,
		},
		output,
		float_format="%.6g",
		overwrite=True,
	)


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


def draw_orientations(
	count: int, generator: np.random.Generator
) -> np.ndarray:
	"""Draw rotations with every viewing direction as likely as another."""
	return euler_matrices(
		generator.uniform(0, 360, count),
		np.degrees(np.arccos(generator.uniform(-1, 1, count))),
		generator.uniform(0, 360, count),
	)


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


@dataclasses.dataclass
class Sampling:
	"""The search of an iteration.

	`order` is the HEALPix order of the orientations of the coarse pass,
	and the shifts of that pass are `offset_step` apart up to
	`offset_range`, in pixels. `perturbation` is the fraction of a step the
	grids are moved by.
	"""

	order: int
	offset_range: float
	offset_step: float
	perturbation: float = 0.0

	@property
	def step(self) -> float:
		"""The step between orientations of the coarse pass, in degrees."""
		return 60 / 2**self.order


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


@dataclasses.dataclass(frozen=True)
class Schedule:
	"""How the mini-batches and the steps change along the run, as RELION's.

	The run has three phases. The `first` iterations take mini-batches of
	the first of `subsets` particles, the last ones of the second, and
	the `middle` ones grow from one to the other. `fudge` is the factor on
	the signal the run ends with.
	"""

	first: int
	middle: int
	subsets: tuple[int, int]
	fudge: float

	def settle(self, iteration: int, span: int) -> float:
		"""Weigh the first regime of a quantity at an iteration.

		From 1 to 0 along a sigmoid, halfway half of `span` iterations after
		the first phase.
		"""
		if span == 0:
			return float(iteration <= self.first)
		exponent = (iteration - self.first - span / 2) / (span / 4)
		return 1 / (10 ** min(exponent, 300.0) + 1)

	def subset(self, iteration: int) -> int:
		"""Count the particles of the mini-batch of an iteration."""
		grown = min(max((iteration - self.first) / max(self.middle, 1), 0), 1)
		first, last = self.subsets
		return round(first + (last - first) * grown)

	def rate(self, iteration: int) -> float:
		"""Get the fraction of the step the map moves by in an iteration."""
		early = self.settle(iteration, self.middle // 2)
		return FIRST_RATE * early + LAST_RATE * (1 - early)

	def fudge_at(self, iteration: int) -> float:
		"""Get the factor on the signal of an iteration, which starts at 1."""
		early = self.settle(iteration, self.middle // 4)
		return early + self.fudge * (1 - early)


@dataclasses.dataclass
class State:
	"""What one iteration leaves to the next, on the host.

	`variance` is the mean of the squared amplitudes of the noise over each
	frequency shell of the spectrum of a particle. `shell` is the last
	frequency shell the mini-batches tell from noise, and `data_vs_prior`
	how much they weigh against the map for each shell of an image.
	`sigma_offset` is the width of the prior of the origins, in pixels,
	`probability` the mean posterior probability of the best hypotheses,
	`moved` the root mean square of the shifts found and `accuracy` the
	smallest rotation, in degrees, and shift, in pixels, that the data tell
	apart. `without_gain` counts the iterations since the resolution last
	improved, and `sample` holds rows of particles of the last mini-batch.
	"""

	sampling: Sampling
	variance: np.ndarray
	sizes: Sizes
	shell: int
	data_vs_prior: np.ndarray
	sigma_offset: float
	probability: float = 0.0
	moved: float = UNMEASURED_CHANGE
	accuracy: tuple[float, float] = (UNMEASURED_CHANGE, UNMEASURED_CHANGE)
	without_gain: int = 0
	sample: slice | None = None


@dataclasses.dataclass
class Model:
	"""The map and the moments of its steps, on the device.

	All are half spectra of the padded map, cropped to the frequencies of
	the iteration. `spectrum` is the map as the sums of the particles give
	it, before the correction of the gridding window. `first` holds the
	first moment of the steps of each half, once there is one, and `second`
	the second moment. `mask` is the soft mask of the map as sampled at
	that size.
	"""

	spectrum: rexlib.Array
	first: list[rexlib.Array] | None
	second: rexlib.Array
	mask: rexlib.Array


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
	`coarse_pixel_size` is that of the coarse pass. `shrink` takes a length
	in pixels of the particles to pixels of the fine pass, and `grow` back.

	`transforms`, of shape (orientations, 1, 3, 4), are the same for every
	particle. They are scaled for the coarse pass, and `child_rotations`
	take the scale out as they refine an orientation. `shifts` are the
	shifts of the coarse pass, and `offsets` the same for the size of that
	pass. `child_shifts` refine a shift.

	`offset_precision` is minus one over twice the variance of the prior of
	the origins. At most `candidates` hypotheses of the coarse pass are
	refined for a particle, those that hold the posterior probability
	`mass`, and a hypothesis of the fine pass is kept above the probability
	`floor`.
	"""

	pixel_size: float
	coarse_pixel_size: float
	shrink: rexlib.Array
	grow: rexlib.Array
	transforms: rexlib.Array
	orientations: int
	shifts: rexlib.Array
	offsets: rexlib.Array
	child_rotations: rexlib.Array
	child_shifts: rexlib.Array
	offset_precision: rexlib.Array
	candidates: int
	mass: rexlib.Array
	floor: rexlib.Array
	zero: rexlib.Array
	never: rexlib.Array
	shift_count: rexlib.Array
	child_shift_count: rexlib.Array
	child_rotation_count: rexlib.Array


@dataclasses.dataclass(frozen=True)
class Shells:
	"""What every batch of an iteration takes for each frequency shell.

	`fine` and `coarse` hold the weight of each shell in the scores of a
	pass and `insert` in the sums of the map. `measured` is 1 for the
	shells the particles are compared with their projections at. All have
	the shape (1, shells): every particle takes the same.
	"""

	fine: rexlib.Array
	coarse: rexlib.Array
	insert: rexlib.Array
	measured: rexlib.Array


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
class Table:
	"""What is known of each particle, on the device, one row for each.

	The rows are in the order the particles are read in. `origins` are in
	pixels of the particles, `transforms` and `shifts` those of the best
	hypothesis of the last mini-batch that held the particle,
	`probabilities` the posterior probability of that hypothesis and
	`significant` the number of hypotheses of the coarse pass that were
	refined.
	"""

	origins: rexlib.Array
	transforms: rexlib.Array
	shifts: rexlib.Array
	probabilities: rexlib.Array
	significant: rexlib.Array

	def rows(self, rows: slice) -> Table:
		"""View the rows of some of the particles."""
		return Table(*(
			rexlib.subarray(getattr(self, field.name), rows)
			for field in dataclasses.fields(self)
		))


@dataclasses.dataclass(frozen=True)
class Accumulators:
	"""The sums of a mini-batch, on the device.

	`numerators` and `denominators` are the half spectra each half of the
	mini-batch adds up to. The rest adds up in double precision. For each
	frequency shell: `image_power` the mean power of the particles, `cross`
	their product with their projections and `projected` the power of the
	projections. Over the particles: `probability` that of their best
	hypotheses, `moved` the squared lengths of the shifts found, in pixels
	of the fine pass, and `offsets` those of the origins the particles are
	left with, in pixels of theirs.
	"""

	numerators: list[rexlib.Array]
	denominators: list[rexlib.Array]
	image_power: rexlib.Array
	cross: rexlib.Array
	projected: rexlib.Array
	probability: rexlib.Array
	moved: rexlib.Array
	offsets: rexlib.Array


@dataclasses.dataclass(frozen=True)
class Correlation:
	"""The sums of `correlate_ctf_slices` for a batch of particles.

	`cross` and `power` have the shape (particles, shells).
	"""

	cross: rexlib.Array
	power: rexlib.Array


@dataclasses.dataclass(frozen=True)
class Seed:
	"""The sums the first map and the first noise spectrum are made of.

	`numerator` and `denominator` add the particles up at random
	orientations, `power` their power in each frequency shell and `total`
	their spectra.
	"""

	numerator: rexlib.Array
	denominator: rexlib.Array
	power: rexlib.Array
	total: rexlib.Array


@dataclasses.dataclass(frozen=True)
class Alignment:
	"""What the particles of a mini-batch are aligned with.

	`mask` is the soft mask of the particles.
	"""

	reference: Reference
	mask: rexlib.Array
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


def make_soft_mask(
	size: int, axes: int, radius: float, edge: float
) -> np.ndarray:
	"""Make a mask that is 1 within a radius and falls to 0 over an edge.

	The edge is a raised cosine outside the radius, as RELION's.
	"""
	axis = (np.arange(size) - size // 2) ** 2
	squared = axis
	for _ in range(axes - 1):
		squared = squared[..., None] + axis
	beyond = np.clip((np.sqrt(squared) - radius) / edge, 0, 1)
	return (0.5 + 0.5 * np.cos(np.pi * beyond)).astype(REAL)


def make_volume_mask(
	imaging: Imaging, sizes: Sizes,
	copy: rexlib.dispatch.ExecutionContext,
) -> rexlib.Array:
	"""Make the mask of the map as an iteration holds it.

	The map is the padded one sampled on as many voxels as the iteration
	compares frequencies, so its voxels are larger than the pixels of the
	particles, and the mask as many times smaller.
	"""
	coarser = sizes.volume / sizes.padded
	radius = imaging.diameter / (2 * imaging.pixel_size) * coarser
	return to_device_array(
		make_soft_mask(sizes.volume, 3, radius, MASK_EDGE * coarser), copy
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
	spectrum: rexlib.Array, shell: float,
	copy: rexlib.dispatch.ExecutionContext,
) -> None:
	"""Filter the half spectrum of a map to its shells below one, in place."""
	extent = spectrum.shape[0]
	profile = to_device_array(make_low_pass(extent, shell), copy)
	multiply_spectrum(
		spectrum, rexlib.em.radial_half_spectrum_3d(profile, extent)
	)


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


def resize_model(
	model: Model, imaging: Imaging, sizes: Sizes,
	copy: rexlib.dispatch.ExecutionContext,
) -> None:
	"""Take the map and its moments to the size of an iteration.

	The frequencies a larger size adds hold no map and no first moment yet,
	and a second moment of 1, as at the start.
	"""
	extent = sizes.volume
	if model.spectrum.shape[0] == extent:
		return
	one = scalar(1)
	model.spectrum = resize_half_spectrum_3d(model.spectrum, extent)
	if model.first is not None:
		model.first = [
			resize_half_spectrum_3d(moment, extent) for moment in model.first
		]
	model.second = resize_half_spectrum_3d(model.second - one, extent) + one
	model.mask = make_volume_mask(imaging, sizes, copy)


def mask_map(model: Model) -> None:
	"""Mask the map in real space.

	The correction of the gridding window multiplies each voxel too, so the
	mask of the corrected map is that of this one.
	"""
	extent = model.spectrum.shape[0]
	volume = rexlib.irfft3(model.spectrum, extent)
	model.spectrum = rexlib.rfft3(
		rexlib.multiply(volume, model.mask, out=volume)
	)


def make_reference(model: Model, imaging: Imaging) -> Reference:
	"""Make the half spectrum the particles of an iteration are compared with.

	The sums of the particles give the map times the transform of the
	gridding window, and `match_ctf_slices` interpolates a spectrum with
	that window, which multiplies the map by its transform once more. So
	the map is divided by it twice.
	"""
	extent = model.spectrum.shape[0]
	volume = rexlib.irfft3(model.spectrum, extent)
	for _ in range(2):
		volume = rexlib.em.correct_gridding_3d(volume, imaging.window, extent)
	service = rexlib.dispatch.get_program_service(
		rexlib.get_default_catalog()
	)
	return Reference(
		spectrum=rexlib.rfft3(volume),
		context=rexlib.get_active_execution_context().with_dispatcher(
			rexlib.dispatch.make_eager_dispatcher(service)
		),
	)


def make_map(model: Model, imaging: Imaging, sizes: Sizes) -> np.ndarray:
	"""Read the map on the voxels of the particles.

	Its spectrum is padded with zeros to the frequencies of the box of the
	particles before the transform, and the map cropped to the box and
	corrected for the gridding window.
	"""
	size, big = imaging.size, sizes.padded
	volume = rexlib.irfft3(resize_half_spectrum_3d(model.spectrum, big), big)
	start = big // 2 - size // 2
	box = rexlib.subarray(volume, (slice(start, start + size),) * 3)
	return to_host_array(
		rexlib.em.correct_gridding_3d(box, imaging.window, big)
	)


def choose_coarse_size(sampling: Sampling, imaging: Imaging, fine: int) -> int:
	"""Choose the size of the coarse pass of a search, as RELION does.

	What its angular step tells apart across the particle, and no less than
	the lowest resolution of a map.
	"""
	told_apart = sampling.step / 360 * math.pi * imaging.diameter / 1.2
	coarse = 2 * math.ceil(imaging.size * imaging.pixel_size / told_apart)
	return min(max(coarse, 2 * (LOWEST_SHELL + 1)), fine)


def choose_sizes(state: State, imaging: Imaging, pad: float) -> Sizes:
	"""Choose the sizes of an iteration, as RELION does.

	The particles are compared some shells beyond the last one the
	mini-batches tell from noise.
	"""
	size = imaging.size
	fine = min(2 * (state.shell + SHELLS_AHEAD), size)
	return Sizes(
		fine=fine,
		coarse=choose_coarse_size(state.sampling, imaging, fine),
		volume=round(pad * fine / 2) * 2,
		padded=round(pad * size / 2) * 2,
	)


def make_search(
	state: State, imaging: Imaging, arguments: argparse.Namespace,
	copy: rexlib.dispatch.ExecutionContext,
) -> Search:
	"""Make the hypotheses of the search of an iteration.

	The particles are cropped in Fourier space, twice. A frequency of a
	cropped image is the same frequency of the image, so a shift and the
	pixel size are scaled by the ratio of the sizes. The reference holds
	the frequencies of the fine pass, whose transforms are rotations, and
	those of the coarse pass are scaled as its shifts are.
	"""
	sampling, sizes = state.sampling, state.sizes
	shrink = sizes.fine / imaging.size
	scale = sizes.coarse / sizes.fine
	shifts = make_shifts(sampling) * shrink
	centre = (sizes.fine // 2) * scale - sizes.coarse // 2
	turns = make_orientations(sampling)
	matrices = np.zeros((len(turns), 1, 3, 4))
	matrices[:, 0, :, :3] = turns * scale

	children = make_child_rotations(sampling.step) / scale
	child_shifts = make_child_shifts(sampling.offset_step) * shrink
	candidates = min(arguments.candidates, len(turns) * len(shifts))
	hypotheses = candidates * len(children) * len(child_shifts)
	deviation = state.sigma_offset * shrink
	return Search(
		pixel_size=imaging.pixel_size / shrink,
		coarse_pixel_size=imaging.pixel_size / (shrink * scale),
		shrink=scalar(shrink),
		grow=scalar(1 / shrink),
		transforms=to_device_array(matrices, copy),
		orientations=len(turns),
		shifts=to_device_array(shifts, copy),
		offsets=to_device_array(shifts * scale + centre, copy),
		child_rotations=to_device_array(children[:, None], copy),
		child_shifts=to_device_array(child_shifts, copy),
		offset_precision=scalar(-0.5 / deviation**2),
		candidates=candidates,
		mass=scalar(arguments.mass),
		floor=scalar((1 - arguments.mass) / hypotheses),
		zero=scalar(0),
		never=scalar(-math.inf),
		shift_count=scalar(len(shifts), INT64),
		child_shift_count=scalar(len(child_shifts), INT64),
		child_rotation_count=scalar(len(children), INT64),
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
	state: State, copy: rexlib.dispatch.ExecutionContext
) -> Shells:
	"""Make what every batch of an iteration takes for each frequency shell.

	The weight of a shell is one over twice the variance of its noise: the
	scores add over the whole spectrum, which holds every independent
	frequency twice. Shell 0 is not compared, as in RELION: the mean of an
	image says nothing about its orientation. A pass compares the shells
	below the Nyquist frequency of its size.
	"""
	sizes = state.sizes
	fine, coarse = sizes.fine // 2 + 1, sizes.coarse // 2 + 1
	weights = 0.5 / state.variance
	compared = weights.copy()
	compared[0] = 0.0

	def below_nyquist(profile: np.ndarray, shells: int) -> rexlib.Array:
		kept = profile[:shells].copy()
		kept[shells - 1:] = 0
		return to_device_array(kept[None], copy)

	return Shells(
		fine=below_nyquist(compared, fine),
		coarse=below_nyquist(compared, coarse),
		insert=below_nyquist(2 * weights, fine),
		measured=below_nyquist(np.ones_like(weights), fine),
	)


# -- Expectation ----------------------------------------------------------

def transform(batch: Batch, found: Table, work: Alignment) -> None:
	"""Take the particles of a batch to Fourier space, at the sizes compared.

	A particle is masked, and moved by the origin of its row once cropped.
	"""
	shells, search = work.shells, work.search
	whole = rexlib.rfft2(batch.images * work.mask)
	batch.power = rexlib.em.half_spectrum_radial_average_2d(
		rexlib.square(rexlib.abs(whole))
	)
	batch.origins = found.origins * search.shrink
	batch.spectra = rexlib.em.translate_half_spectrum_2d(
		rexlib.em.resize_half_spectrum_2d(whole, work.sizes.fine),
		batch.origins,
	)
	batch.fine = Spectra(batch.spectra, shells.fine, search.pixel_size)
	batch.coarse = Spectra(
		rexlib.em.resize_half_spectrum_2d(batch.spectra, work.sizes.coarse),
		shells.coarse,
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
) -> tuple[rexlib.Array, rexlib.Array]:
	"""Score every particle at every orientation and shift of the search.

	Returns the scores, of shape (particles, orientations, shifts), and the
	prior of the shifts. Only the transforms change along the orientations,
	so a slice of the reference is extracted once for all the particles
	and shifts.

	The pass only ranks the hypotheses, so the linear window may weigh the
	voxels coarsely where the device has a faster way to.
	"""
	search = work.search
	count, orientations = len(batch), search.orientations
	offset_prior = weigh_offsets(batch, search)
	shifts = offset_prior.shape[1]
	prior = rexlib.broadcast_to(
		rexlib.reshape(offset_prior, (count, 1, shifts)),
		(count, orientations, shifts),
	)
	scores = score(
		prior, batch.coarse, search.transforms, search.offsets, batch, work,
		weight_precision="coarse",
	)
	return scores, offset_prior


def refine_candidates(
	scores: rexlib.Array, offset_prior: rexlib.Array, search: Search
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
	matrices = rexlib.take_along_axis(
		rexlib.reshape(search.transforms, (1, orientations, 3, 4)),
		rexlib.reshape(orientation, (*each_candidate, 1, 1)),
		1,
	)
	moves = rexlib.take_along_axis(
		rexlib.subarray(search.shifts, None),
		rexlib.reshape(shift, (*each_candidate, 1)),
		1,
	)
	prior = rexlib.where(
		refined, rexlib.take_along_axis(offset_prior, shift, 1), search.never
	)

	rotations = search.child_rotations.shape[0]
	moves_of_child = search.child_shifts.shape[0]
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
	posterior = rexlib.softmax(scores, axes=(1, 2, 3))
	return rexlib.where(
		rexlib.greater(posterior, search.floor), posterior, search.zero,
		out=posterior,
	)


def pick_best(
	posterior: rexlib.Array, children: Children, search: Search,
	found: Table,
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
	"""Add a batch to the sums of a half of the mini-batch.

	A particle goes in once for each hypothesis of its fine pass, weighted
	by the posterior probability of the hypothesis. A hypothesis whose
	probability is 0 adds nothing and is not read. The shells weigh one
	over their variance, twice what they weigh in a score.
	"""
	each_particle = (slice(None), None, None, None)
	rexlib.em.insert_ctf_slices(
		numerator,
		denominator,
		rexlib.subarray(batch.fine.images, each_particle),
		children.transforms,
		rexlib.subarray(batch.ctf, each_particle),
		rexlib.subarray(work.shells.insert, each_particle),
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
	probability is 0 adds nothing and is not read.
	"""
	count, extent = len(batch), work.shells.measured.shape[1]
	each_particle = (slice(None), None, None, None)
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
		rexlib.subarray(work.shells.measured, each_particle),
		work.imaging.window,
		work.imaging.optics,
		batch.fine.pixel_size,
		context=work.reference.context,
	)
	return Correlation(
		cross=rexlib.reshape(cross, (count, extent)),
		power=rexlib.reshape(power, (count, extent)),
	)


def move(found: Table, search: Search) -> None:
	"""Move each particle of a batch by the shift found for it.

	A particle is moved by its origin before it is compared, so its new
	origin is the old one minus the shift.
	"""
	rexlib.subtract(
		found.origins, found.shifts * search.grow, out=found.origins
	)


def measure(
	batch: Batch, found: Table, correlation: Correlation,
	sums: Accumulators,
) -> None:
	"""Add up what the next iteration is set from.

	For each frequency shell, over the particles: the power of the
	particles, their product with their projections and the power of the
	projections, which give the squared difference between the two. And
	over the particles what the table holds for each.
	"""
	for total, addend in (
		(sums.image_power, batch.power),
		(sums.cross, correlation.cross),
		(sums.projected, correlation.power),
		(sums.probability, found.probabilities),
		(sums.moved, rexlib.vecdot(found.shifts, found.shifts)),
		(sums.offsets, rexlib.vecdot(found.origins, found.origins)),
	):
		added = rexlib.sum(
			addend, axes=(0,), keep_dimensions=len(addend.shape) == 1
		)
		rexlib.add(total, rexlib.cast(added, FLOAT64), out=total)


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


def take_step(
	numerator: rexlib.Array, denominator: rexlib.Array,
	spectrum: rexlib.Array, floor: rexlib.Array,
) -> rexlib.Array:
	"""Turn the sums of a half into its step toward the map of its particles.

	The numerator less the denominator times the map is what the particles
	add up to beyond their projections. Over the denominator it is the
	difference between the map of those particles and the map. As in
	RELION the divisor is at least 1 in its units, which are twice the
	fourth power of the size of a particle times these. The numerator is
	overwritten.
	"""
	explained = rexlib.cast(denominator, COMPLEX64) * spectrum
	rexlib.subtract(numerator, explained, out=numerator)
	divisor = rexlib.cast(rexlib.maximum(denominator, floor), COMPLEX64)
	return rexlib.divide(numerator, divisor, out=numerator)


def update_moments(model: Model, steps: list[rexlib.Array]) -> rexlib.Array:
	"""Add the steps of the two halves to the moments, and get the step taken.

	RELION's VDAM. The first moment of a half is a running mean of its
	steps. The second moment is a running mean of the squared difference
	between the steps of the two halves over the squared amplitude of
	their mean: how noisy a frequency is. The step taken is the mean of the
	first moments over the root of the second.
	"""
	tiny = scalar(TINY)
	if model.first is None:
		model.first = steps
	else:
		kept, taken = (
			scalar(value, COMPLEX64)
			for value in (FIRST_MOMENT_DECAY, 1 - FIRST_MOMENT_DECAY)
		)
		model.first = [
			moment * kept + step * taken
			for moment, step in zip(model.first, steps, strict=True)
		]
	apart = rexlib.square(rexlib.abs(steps[1] - steps[0]))
	level = rexlib.square(rexlib.abs(steps[0] + steps[1])) * scalar(0.25)
	noisy = apart / (level + tiny)
	model.second = (
		model.second * scalar(SECOND_MOMENT_DECAY)
		+ noisy * scalar(1 - SECOND_MOMENT_DECAY)
	)
	mean = (model.first[0] + model.first[1]) * scalar(0.5, COMPLEX64)
	return mean / rexlib.cast(rexlib.sqrt(model.second) + tiny, COMPLEX64)


def update_map(
	model: Model, sums: Accumulators, rate: float, fudge: float, size: int
) -> None:
	"""Move the map a step toward what the mini-batch adds up to.

	As RELION, each frequency shell trusts the step by what the two halves
	agree on: the mean amplitude of the map, times twice the factor on the
	signal, against the mean amplitude of the difference between the first
	moments. The map moves by `rate` times the step it trusts, and shrinks
	by `rate` times what it does not. A shell without particles is left as
	it is. The map is masked afterwards.
	"""
	extent = model.spectrum.shape[0]
	zero, one, tiny = scalar(0), scalar(1), scalar(TINY)
	floor = scalar(1 / (2 * size**4))
	steps = [
		take_step(numerator, denominator, model.spectrum, floor)
		for numerator, denominator in zip(
			sums.numerators, sums.denominators, strict=True
		)
	]
	step = update_moments(model, steps)

	noise = rexlib.em.half_spectrum_radial_average_3d(
		rexlib.abs(model.first[0] - model.first[1])
	)
	signal = rexlib.em.half_spectrum_radial_average_3d(
		rexlib.abs(model.spectrum)
	) * scalar(2 * fudge)
	held = rexlib.greater(noise, zero)
	trust = rexlib.where(
		held, signal / rexlib.maximum(signal + noise, tiny), zero
	)
	taken = trust * scalar(rate)
	kept = rexlib.where(held, taken + scalar(1 - rate), one)
	model.spectrum = (
		model.spectrum * rexlib.cast(
			rexlib.em.radial_half_spectrum_3d(kept, extent), COMPLEX64
		)
		+ step * rexlib.cast(
			rexlib.em.radial_half_spectrum_3d(taken, extent), COMPLEX64
		)
	)
	mask_map(model)


def weigh_data_against_prior(
	model: Model, sums: Accumulators, sizes: Sizes, size: int, fudge: float
) -> np.ndarray:
	"""Tell how much a mini-batch weighs against the map in each shell.

	RELION's data versus prior: the mean of the denominator of the first
	half over a shell, times the mean power of the map there and the factor
	on the signal. A padded spectrum spreads the particles over as many
	times more voxels as the cube of the padding. A shell of an image holds
	the shells of the padded spectrum that round to it, each counting as
	the sphere it is. Beyond the size compared it is 0.
	"""
	big, fine = sizes.volume, sizes.fine
	weight = to_host_array(
		rexlib.em.half_spectrum_radial_average_3d(sums.denominators[0])
	)
	power = to_host_array(rexlib.em.half_spectrum_radial_average_3d(
		rexlib.square(rexlib.abs(model.spectrum))
	))
	ratio = fudge * (big / fine) ** 3 * weight.astype(np.float64) * power
	padded = np.arange(big // 2 + 1)
	shell = np.floor(padded * fine / big + 0.5).astype(np.int64)
	area = np.maximum(padded, 0.5) ** 2
	shells = size // 2 + 1
	total = np.bincount(shell, ratio * area, minlength=shells)[:shells]
	count = np.bincount(shell, area, minlength=shells)[:shells]
	data_vs_prior = total / np.where(count > 0, count, 1)
	data_vs_prior[fine // 2:] = 0
	return data_vs_prior


def find_last_shell(data_vs_prior: np.ndarray) -> int:
	"""Find the last shell a mini-batch tells from noise, as RELION does.

	The shell before the first where the particles weigh less than the
	map. When they weigh more again more than 3 shells further, the last
	shell where they do.
	"""
	below = np.flatnonzero(data_vs_prior[1:] < 1)
	shell = int(below[0]) if len(below) > 0 else len(data_vs_prior) - 1
	above = np.flatnonzero(data_vs_prior > 1)
	if len(above) > 0 and above[-1] > shell + 3:
		shell = int(above[-1])
	return max(shell, LOWEST_SHELL)


# -- Stages ---------------------------------------------------------------

@dataclasses.dataclass(eq=False)
class Batch:
	"""Particles on the device, and what is made of them.

	`rows` tells which rows of the order they are read in they hold, and
	`matrices` the orientations of the first map, for the batches that make
	it. `spectra` are their half spectra, as the last stage reads them, and
	`fine` and `coarse` what the two passes compare. `origins` are in
	pixels of the size compared and `power` is the power of each particle
	in every shell of the whole image.

	A batch is kept until the device is done with it. Memory given back
	earlier would be reused by the copy of a later batch, which would then
	wait for this one.
	"""

	rows: slice
	images: rexlib.Array
	ctf: rexlib.Array
	matrices: rexlib.Array | None = None
	spectra: rexlib.Array | None = None
	fine: Spectra | None = None
	coarse: Spectra | None = None
	origins: rexlib.Array | None = None
	power: rexlib.Array | None = None

	def __len__(self) -> int:
		"""Count the particles."""
		return self.images.shape[0]

	def wait(self) -> None:
		"""Wait until the last use of the spectra of the batch."""
		rexlib.wait(self.spectra)


def read_batches(
	run: Run, rows: slice, columns: dict[str, np.ndarray]
) -> vitrio.data.DataLoader:
	"""Read some rows of the order of the particles in batches, ahead of use.

	A batch holds the images of its particles, their CTF parameters and a
	row of each column.
	"""
	arguments, order = run.arguments, run.order[rows]
	dataset = vitrio.data.Dataset({
		"image": run.images.subset(order),
		"ctf": run.ctf[order],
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


def read_epochs(run: Run) -> Iterator[dict[str, rexlib.Array]]:
	"""Read the particles in their order, again and again.

	The reading goes on ahead of what is drawn, whatever the host and the
	device do meanwhile.
	"""
	batches = read_batches(run, slice(None), {})
	while True:
		yield from batches


def upload(
	batches: Iterable[dict[str, rexlib.Array]],
	total: int,
	size: int,
	copy: rexlib.dispatch.ExecutionContext,
) -> Iterator[Batch]:
	"""Start copying each batch to the device.

	The batches follow each other along `total` rows, and start over.
	"""
	start = 0
	for batch in batches:
		count = len(batch["image"])
		images = rexlib.reshape(batch["image"], [count, size, size])
		yield Batch(
			slice(start, start + count),
			rexlib.to_device(images, copy),
			rexlib.to_device(batch["ctf"], copy),
			rexlib.to_device(batch["matrix"], copy)
			if "matrix" in batch else None,
		)
		start = (start + count) % total


def insert_at_random(
	batches: Iterable[Batch], seed: Seed, work: Alignment
) -> Iterator[Batch]:
	"""Start adding each batch to the sums of the first map and of the noise.

	A particle is masked and goes in as it is read, not centred, at the
	orientation drawn for it.
	"""
	fine = work.sizes.fine
	for batch in batches:
		whole = rexlib.rfft2(batch.images * work.mask)
		shells = rexlib.em.half_spectrum_radial_average_2d(
			rexlib.square(rexlib.abs(whole))
		)
		rexlib.add(seed.power, rexlib.sum(shells, axes=(0,)), out=seed.power)
		rexlib.add(seed.total, rexlib.sum(whole, axes=(0,)), out=seed.total)
		batch.spectra = rexlib.em.resize_half_spectrum_2d(whole, fine)
		rexlib.em.insert_ctf_slices(
			seed.numerator,
			seed.denominator,
			batch.spectra,
			batch.matrices,
			batch.ctf,
			work.shells.measured,
			work.imaging.window,
			work.imaging.optics,
			work.search.pixel_size,
			numerator_out=seed.numerator,
			denominator_out=seed.denominator,
		)
		yield batch


def align(
	batches: Iterable[Batch], work: Alignment, sums: Accumulators,
	table: Table, batch_size: int,
) -> Iterator[Batch]:
	"""Start aligning each batch and adding it to the sums of its half.

	The batches of the order of the particles go to one half and the other
	in turn, so a particle is always in the same one.
	"""
	search = work.search
	for batch in batches:
		found = table.rows(batch.rows)
		half = batch.rows.start // batch_size % 2
		transform(batch, found, work)
		scores, offset_prior = match_coarse(batch, work)
		children = refine_candidates(scores, offset_prior, search)
		posterior = match_fine(batch, children, work)
		pick_best(posterior, children, search, found)
		insert(
			batch, children, posterior, sums.numerators[half],
			sums.denominators[half], work,
		)
		correlation = correlate(batch, children, posterior, work)
		move(found, search)
		measure(batch, found, correlation, sums)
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


def complete(batches: Iterable[Batch], in_flight: int) -> tuple[int, int]:
	"""Draw every batch through the stages, and wait for each in turn.

	No batch is left when it returns. Returns the first row of the batches
	and the number of their particles.
	"""
	first, count = None, 0
	for batch in keep_in_flight(batches, in_flight):
		batch.wait()
		first = batch.rows.start if first is None else first
		count += len(batch)
	return first, count


# -- Iteration ------------------------------------------------------------

@dataclasses.dataclass(frozen=True)
class Run:
	"""What every iteration takes of the command line and the files.

	`order` is the order the particles are read in, and `mask` the soft
	mask of a particle, on the device.
	"""

	particles: pd.DataFrame
	imaging: Imaging
	order: np.ndarray
	ctf: np.ndarray
	images: vitrio.data.ImageSource
	stacks: int
	mask: rexlib.Array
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


def make_schedule(count: int, arguments: argparse.Namespace) -> Schedule:
	"""Make the schedule of a run over some particles, as RELION does."""
	def choose(asked: int | None, rule: tuple[float, int, int]) -> int:
		fraction, least, most = rule
		chosen = min(max(round(fraction * count), least), most)
		return min(chosen if asked is None else asked, count)

	iterations = arguments.iterations
	first = int(FIRST_PHASE * iterations)
	return Schedule(
		first=first,
		middle=iterations - first - int(LAST_PHASE * iterations),
		subsets=(
			choose(arguments.ini_subset, FIRST_SUBSET),
			choose(arguments.fin_subset, LAST_SUBSET),
		),
		fudge=arguments.tau2_fudge,
	)


def make_sums(sizes: Sizes, size: int) -> Accumulators:
	"""Make the sums of a mini-batch on the device, all of them 0."""
	big, fine = sizes.volume, sizes.fine
	shape = [big, big, big // 2 + 1]
	return Accumulators(
		numerators=[rexlib.zeros(shape, COMPLEX64) for _ in range(2)],
		denominators=[rexlib.zeros(shape, FLOAT32) for _ in range(2)],
		image_power=rexlib.zeros([size // 2 + 1], FLOAT64),
		cross=rexlib.zeros([fine // 2 + 1], FLOAT64),
		projected=rexlib.zeros([fine // 2 + 1], FLOAT64),
		probability=rexlib.zeros([1], FLOAT64),
		moved=rexlib.zeros([1], FLOAT64),
		offsets=rexlib.zeros([1], FLOAT64),
	)


def make_table(count: int) -> Table:
	"""Make the rows of the particles on the device, all of them 0."""
	return Table(
		origins=rexlib.zeros([count, 2], FLOAT32),
		transforms=rexlib.zeros([count, 3, 4], FLOAT32),
		shifts=rexlib.zeros([count, 2], FLOAT32),
		probabilities=rexlib.zeros([count], FLOAT32),
		significant=rexlib.zeros([count], INT64),
	)


def make_blobs(
	volume: np.ndarray, diameter: float, generator: np.random.Generator
) -> np.ndarray:
	"""Make a map of random blobs with the density of another, as RELION.

	Two sets of Gaussian blobs, a tenth of the diameter wide, around
	centres drawn from a Gaussian a sixth of the diameter wide. A blob is
	as high as the map at its centre. The second set is taken off the
	first, halved, and the result has the standard deviation of the map.
	`diameter` is in voxels.
	"""
	size = volume.shape[0]
	grid = np.indices(volume.shape) - size // 2
	sets = []
	for _ in range(2):
		total = np.zeros(volume.shape)
		for centre in generator.normal(0, diameter / 6, (BLOBS, 3)):
			voxel = np.round(centre).astype(int) + size // 2
			voxel = np.clip(voxel, 0, size - 1)
			squared = ((grid - centre[:, None, None, None]) ** 2).sum(axis=0)
			blob = np.exp(-squared * (10 / diameter) ** 2)
			blob[squared > (diameter / 3) ** 2] = 0
			total += abs(volume[tuple(voxel)]) * blob
		sets.append(total)
	blobs = sets[0] - sets[1] / 2
	deviation = blobs.std()
	if deviation == 0:
		message = "The particles add up to nothing to start a map from"
		raise SystemExit(message)
	return blobs * volume.std() / deviation


def start(run: Run, generator: np.random.Generator) -> tuple[State, Model]:
	"""Make the state and the map the first iteration starts from.

	As RELION: the first particles, at random orientations, add up to a
	map with the density of the particle and no shape, which gives random
	blobs their height. The blobs, filtered to the first resolution and
	masked, are the first map. The same particles give the first noise
	spectrum: the mean over them of the power of each shell, minus the
	power of their mean. What they hold of the signal beyond their mean
	counts as noise.
	"""
	imaging, arguments, copy = run.imaging, run.arguments, run.copy
	size = imaging.size
	count = min(len(run.order), NOISE_PARTICLES)
	state = State(
		sampling=Sampling(
			order=arguments.healpix_order,
			offset_range=arguments.offset_range,
			offset_step=arguments.offset_step,
		),
		variance=np.ones(size // 2 + 1),
		sizes=Sizes(size, size, 0, 0),
		shell=max(round(FIRST_RESOLUTION * size), LOWEST_SHELL),
		data_vs_prior=np.zeros(size // 2 + 1),
		sigma_offset=FIRST_SIGMA_OFFSET / imaging.pixel_size,
	)
	state.sizes = sizes = choose_sizes(state, imaging, arguments.pad)
	big = sizes.volume
	shape = [big, big, big // 2 + 1]
	seed = Seed(
		numerator=rexlib.zeros(shape, COMPLEX64),
		denominator=rexlib.zeros(shape, FLOAT32),
		power=rexlib.zeros([size // 2 + 1], FLOAT32),
		total=rexlib.zeros([size, size // 2 + 1], COMPLEX64),
	)
	work = Alignment(
		None, run.mask, make_shells(state, copy),
		make_search(state, imaging, arguments, copy), sizes, imaging,
	)
	matrices = np.zeros((count, 3, 4))
	matrices[:, :, :3] = draw_orientations(count, generator)
	batches = read_batches(run, slice(0, count), {"matrix": matrices})
	complete(
		insert_at_random(upload(batches, count, size, copy), seed, work),
		arguments.in_flight,
	)

	mean = rexlib.square(rexlib.abs(seed.total)) * scalar(1 / count**2)
	of_mean = rexlib.em.half_spectrum_radial_average_2d(mean)
	state.variance = replace_negatives(
		to_host_array(seed.power).astype(np.float64) / count
		- to_host_array(of_mean)
	)

	cut = state.shell * big / sizes.fine
	spectrum = divide(seed.numerator, seed.denominator, None)
	low_pass(spectrum, cut, copy)
	coarser = big / sizes.padded
	blobs = make_blobs(
		to_host_array(rexlib.irfft3(spectrum, big)),
		imaging.diameter / imaging.pixel_size * coarser, generator,
	)
	model = Model(
		spectrum=rexlib.rfft3(to_device_array(blobs, copy)),
		first=None,
		second=rexlib.ones(shape, FLOAT32),
		mask=make_volume_mask(imaging, sizes, copy),
	)
	low_pass(model.spectrum, cut, copy)
	mask_map(model)
	return state, model


def update_sampling(state: State, finest: int) -> None:
	"""Make the search finer once the resolution stops improving, as RELION.

	The step of the fine pass stays above three quarters of the rotation
	the data tell apart. The shifts follow what the data tell apart too,
	within a range that follows how far the particles still move.
	"""
	sampling = state.sampling
	rotation, shift = state.accuracy
	if (
		state.without_gain < 1 or sampling.order >= finest
		or sampling.step / 2 < 0.75 * rotation
	):
		return
	step = 2 * min(1.5, 0.75 * shift)
	reach = min(1.3 * sampling.offset_range, 5 * state.moved)
	reach = max(reach, 1.5 * step)
	if reach > 4 * step:
		reach /= 2
	if reach > 4 * step:
		step = reach / 4
	sampling.order += 1
	if step <= sampling.offset_step:
		sampling.offset_step, sampling.offset_range = step, reach
	state.without_gain = 0


def prepare(
	run: Run, state: State, model: Model, table: Table, update: bool
) -> Alignment:
	"""Make what the mini-batch of an iteration is aligned with.

	With `update`, the accuracy of the poses is estimated first, from
	particles of the last mini-batch, and the search made finer if it has
	to be.
	"""
	imaging, arguments, copy = run.imaging, run.arguments, run.copy
	state.sizes = choose_sizes(state, imaging, arguments.pad)
	resize_model(model, imaging, state.sizes, copy)
	reference = make_reference(model, imaging)
	if update and state.sample is not None:
		probe = Alignment(
			reference, run.mask, make_shells(state, copy),
			make_search(state, imaging, arguments, copy), state.sizes, imaging,
		)
		state.accuracy = estimate_accuracy(
			rexlib.subarray(table.transforms, state.sample),
			to_device_array(run.ctf[run.order[state.sample]], copy),
			probe.shells.fine, probe, copy,
		)
		update_sampling(state, arguments.finest_healpix_order)
		state.sizes = choose_sizes(state, imaging, arguments.pad)
	return Alignment(
		reference, run.mask, make_shells(state, copy),
		make_search(state, imaging, arguments, copy), state.sizes, imaging,
	)


def read_sums(
	run: Run, state: State, sums: Accumulators, rows: tuple[int, int]
) -> None:
	"""Read what a mini-batch found, and update the model with it.

	The variance of the noise in a shell is the mean of the squared
	differences over the particles and the frequencies of the shell, and
	beyond the shells compared the power of the particles. As RELION, the
	model moves a tenth of the way to what the mini-batch gives.
	"""
	imaging = run.imaging
	size, fine = imaging.size, state.sizes.fine
	first, count = rows
	frequencies = count_frequencies(size)
	residual = to_host_array(sums.image_power) * frequencies
	residual[:fine // 2 + 1] += (
		to_host_array(sums.projected) - 2 * to_host_array(sums.cross)
	)
	variance = replace_negatives(residual / (count * frequencies))
	state.variance = (
		MODEL_DECAY * state.variance + (1 - MODEL_DECAY) * variance
	)

	offsets = float(to_host_array(sums.offsets)[0]) / (2 * count)
	offsets = (
		MODEL_DECAY * state.sigma_offset**2 + (1 - MODEL_DECAY) * offsets
	)
	state.sigma_offset = math.sqrt(max(
		offsets, SMALLEST_SIGMA2_OFFSET / imaging.pixel_size**2
	))
	moved = float(to_host_array(sums.moved)[0]) / (2 * count)
	state.moved = math.sqrt(moved) * size / fine
	state.probability = float(to_host_array(sums.probability)[0]) / count
	state.sample = slice(
		first, min(first + min(count, ACCURACY_PARTICLES), len(run.order))
	)


def update_resolution(state: State) -> None:
	"""Find the resolution of the next iteration, and whether it improves."""
	shell = find_last_shell(state.data_vs_prior)
	state.without_gain = state.without_gain + 1 if shell <= state.shell else 0
	state.shell = shell


def report(state: State, imaging: Imaging, iteration: int, subset: int) -> str:
	"""Tell what an iteration found."""
	sampling = state.sampling
	return (
		f"Iteration {iteration}: {resolution_of(state.shell, imaging):.2f} A "
		f"from {subset} particles compared at {state.sizes.fine} px "
		f"({state.sizes.coarse} px coarse), search of "
		f"{sampling.step / 2:.3g} degrees and "
		f"{sampling.offset_step / 2:.3g} px within "
		f"{sampling.offset_range:.3g} px; accurate to "
		f"{state.accuracy[0]:.3g} degrees and {state.accuracy[1]:.3g} px; "
		f"mean best probability {state.probability:.3g}"
	)


def write_iteration(
	run: Run, state: State, model: Model, table: Table, optics,
	names: tuple[str, float],
) -> None:
	"""Write the files of an iteration, named as RELION names them."""
	prefix, fudge = names
	vio.write_single(
		make_map(model, run.imaging, state.sizes), f"{prefix}_class001.mrc"
	)
	write_particles(run, optics, table, Path(f"{prefix}_data.star"))
	write_model(state, run.imaging, fudge, Path(f"{prefix}_model.star"))


def reconstruct(run: Run, optics, generator: np.random.Generator) -> None:
	"""Iterate over mini-batches of the particles, and write the last map.

	The batches of a mini-batch are the next ones of a stream that never
	ends, so the particles of the next mini-batch are read while this one
	is aligned and the map updated.
	"""
	imaging, arguments, copy = run.imaging, run.arguments, run.copy
	output, size = arguments.output, imaging.size
	every, iterations = arguments.write_every, arguments.iterations
	output.parent.mkdir(parents=True, exist_ok=True)
	schedule = make_schedule(len(run.order), arguments)
	state, model = start(run, generator)
	table = make_table(len(run.order))
	stream = upload(read_epochs(run), len(run.order), size, copy)
	progress = tqdm(range(1, iterations + 1), unit="iteration")
	for iteration in progress:
		fudge = schedule.fudge_at(iteration)
		subset = schedule.subset(iteration)
		state.sampling.perturbation = generator.uniform(
			-LARGEST_PERTURBATION, LARGEST_PERTURBATION
		)
		update = iteration > 1 and (iteration - 1) % every == 0
		work = prepare(run, state, model, table, update)
		sums = make_sums(state.sizes, size)
		batches = itertools.islice(
			stream, 2 * math.ceil(subset / (2 * arguments.batch_size))
		)
		rows = complete(
			align(batches, work, sums, table, arguments.batch_size),
			arguments.in_flight,
		)
		update_map(model, sums, schedule.rate(iteration), fudge, size)

		read_sums(run, state, sums, rows)
		state.data_vs_prior = weigh_data_against_prior(
			model, sums, state.sizes, size, fudge
		)
		update_resolution(state)
		del sums, work
		progress.set_postfix_str(
			f"{resolution_of(state.shell, imaging):.1f} A, "
			f"{rows[1]} particles at {state.sizes.fine} px"
		)
		if iteration % every == 0 or iteration == iterations:
			progress.write(report(state, imaging, iteration, rows[1]))
			write_iteration(
				run, state, model, table, optics,
				(f"{output}_it{iteration:03d}", fudge),
			)
	stream.close()
	path = output.parent / "initial_model.mrc"
	vio.write_single(make_map(model, imaging, state.sizes), str(path))
	print(f"Map written to {path}")


def main() -> None:
	"""Run the reconstruction the command line names."""
	arguments = parse_arguments()
	particles, optics = read_particles(arguments.star, arguments.limit)
	imaging = make_imaging(particles, optics, arguments)
	root = arguments.star.parent if arguments.root is None else arguments.root
	generator = np.random.default_rng(arguments.seed)
	names = particles["rlnImageName"]
	radius = imaging.diameter / (2 * imaging.pixel_size)

	begin = time.perf_counter()
	with open_device(arguments) as compute:
		copy = make_copy_context(compute)
		run = Run(
			particles=particles,
			imaging=imaging,
			order=generator.permutation(len(particles)),
			ctf=make_ctf(particles),
			images=locate_images(names, root, imaging.size),
			stacks=names.str.partition("@")[2].nunique(),
			mask=to_device_array(
				make_soft_mask(imaging.size, 2, radius, MASK_EDGE), copy
			),
			arguments=arguments,
			copy=copy,
		)
		print(
			f"{len(particles)} particles of {imaging.size} px at "
			f"{imaging.pixel_size} A"
		)
		reconstruct(run, optics, generator)
	print(f"Reconstructed in {time.perf_counter() - begin:.1f} s")


if __name__ == "__main__":
	main()
