#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only

"""Run an expectation-maximization iteration on the particles of a STAR file.

One iteration of a 3D refinement with rexlib, from a reference map to the
poses of the particles and the next map, as a global search in two passes:

1. The reference map is divided by the transform of the gridding window
	with `rexlib.em.correct_gridding_3d`, padded and taken to Fourier space
	with `rexlib.rfft3`.
2. Each batch of particles is taken to Fourier space with `rexlib.rfft2`
	and centred with `rexlib.em.translate_half_spectrum_2d`.
3. The weight of each frequency shell comes from the noise spectrum,
	which is the mean power of the first particles minus the power of
	their mean (`rexlib.em.half_spectrum_radial_average_2d`).
4. The spectra are cropped with `rexlib.em.resize_half_spectrum_2d`, and
	`rexlib.em.match_ctf_slices` scores every particle at every
	orientation and shift of the search.
5. `rexlib.logsumexp`, `rexlib.top_k` and `rexlib.cumulative_sum` keep
	the hypotheses that hold nearly all the posterior probability of each
	particle, and `rexlib.take_along_axis` gathers their orientations and
	shifts.
6. Each one is refined into finer orientations and shifts, scored at the
	full size by `rexlib.em.match_ctf_slices` and turned into posterior
	probabilities by `rexlib.softmax`.
7. `rexlib.em.insert_ctf_slices` adds every particle to a numerator and a
	denominator at each of its hypotheses, weighted by its probability.
8. The next map is the numerator over the denominator plus a prior, one
	over the power of the reference in each frequency shell
	(`rexlib.em.half_spectrum_radial_average_3d`), as in RELION.
9. `rexlib.em.correlate_ctf_slices` correlates every particle with its
	projections at the hypotheses of its fine pass, shell by shell. What
	is left of the particles is the noise spectrum of the next iteration,
	and the correlation over the power of the projections is the scale of
	each group of particles.

	python expectation_maximization.py particles.star reference.mrc \
		aligned.star volume.mrc model.star

The model written holds the noise spectrum and the scales found. Given to
the next run with `--previous-model`, they take the place of the first
estimate of the noise and of scales of 1.

The STAR file holds an optics and a particles table. Image names are
relative to `--root`, the directory of the STAR file unless given.
"""

from __future__ import annotations

import argparse
import dataclasses
import math
import time
from pathlib import Path

import numpy as np
import pandas as pd
import rexlib
import starfile
import vitrio as vio
import vitrio.data
from tqdm import tqdm

REAL = np.float32
COMPLEX = np.complex64
GOLDEN_ANGLE = math.pi * (3 - math.sqrt(5))
NOISE_PARTICLES = 1000
FIRST_PRIOR_SHELL = 5
UNDEFINED_RESOLUTION = 999.0
SCALED_DATA_VS_PRIOR = 3.0
WIDEST_SCALE = 5.0


def parse_arguments() -> argparse.Namespace:
	"""Parse the command line."""
	parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
	parser.add_argument(
		"star", type=Path, help="RELION STAR file of the particles"
	)
	parser.add_argument(
		"reference", type=Path, help="MRC file of the reference map"
	)
	parser.add_argument(
		"output", type=Path, help="STAR file of the aligned particles"
	)
	parser.add_argument("volume", type=Path, help="MRC file of the next map")
	parser.add_argument(
		"model", type=Path,
		help="STAR file of the spectra found, in the tables of a RELION model"
	)
	parser.add_argument(
		"-b", "--batch-size", type=int, default=32,
		help="particles aligned per call (default: %(default)s)"
	)
	parser.add_argument(
		"-a", "--angular-step", type=float, default=15.0,
		help="step between orientations, in degrees (default: %(default)s)"
	)
	parser.add_argument(
		"-s", "--offset-step", type=float, default=2.0,
		help="step between shifts, in pixels (default: %(default)s)"
	)
	parser.add_argument(
		"-r", "--offset-range", type=float, default=6.0,
		help="largest shift from the origin of a particle, in pixels "
		"(default: %(default)s)"
	)
	parser.add_argument(
		"-k", "--candidates", type=int, default=64,
		help="hypotheses of the coarse pass refined for each particle, at "
		"most (default: %(default)s)"
	)
	parser.add_argument(
		"-m", "--mass", type=float, default=0.999,
		help="posterior probability the refined hypotheses of a particle "
		"hold (default: %(default)s)"
	)
	parser.add_argument(
		"-p", "--previous-model", type=Path, default=None,
		help="model STAR file of a previous run, or of RELION, for its noise "
		"spectrum and its scales (default: estimated from the particles, "
		"and scales of 1)"
	)
	parser.add_argument(
		"-t", "--tau2-fudge", type=float, default=4.0,
		help="factor on the power of the reference in the prior of the next "
		"map, RELION's T (default: %(default)s)"
	)
	parser.add_argument(
		"--max-resolution", type=float, default=None,
		help="highest resolution compared, in angstroms (default: Nyquist)"
	)
	parser.add_argument(
		"--coarse-resolution", type=float, default=None,
		help="highest resolution of the coarse pass, in angstroms "
		"(default: twice --max-resolution)"
	)
	parser.add_argument(
		"--pad", type=float, default=2.0,
		help="padding of the volume over the box of the particles "
		"(default: %(default)s)"
	)
	parser.add_argument(
		"--window", choices=("nearest", "linear", "kaiser-bessel"),
		default="linear",
		help="gridding window (default: %(default)s)"
	)
	parser.add_argument(
		"--subset", type=int, choices=(1, 2), default=None,
		help="only the particles of this rlnRandomSubset"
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
		"-j", "--threads", type=int, default=None,
		help="threads computing (default: one per hardware thread, or "
		"REXLIB_NUM_THREADS)"
	)
	parser.add_argument(
		"--io-threads", type=int, default=8,
		help="threads reading the particles (default: %(default)s)"
	)
	return parser.parse_args()


# -- STAR file ------------------------------------------------------------

def read_particles(star: Path, subset: int | None, limit: int | None):
	"""Read the particles and the optics groups of a RELION STAR file."""
	data = starfile.read(star, always_dict=True)
	particles = data["particles"]
	optics = data["optics"].set_index("rlnOpticsGroup")
	if subset is not None:
		particles = particles[particles["rlnRandomSubset"] == subset]
	if limit is not None:
		particles = particles.iloc[:limit]
	return particles.reset_index(drop=True), optics


def origin_columns(particles) -> tuple[str, str]:
	"""Name the columns that hold the origins of the particles."""
	if "rlnOriginXAngst" in particles:
		return "rlnOriginXAngst", "rlnOriginYAngst"
	return "rlnOriginX", "rlnOriginY"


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


def make_batches(
	particles,
	columns: dict[str, np.ndarray],
	root: Path,
	arguments: argparse.Namespace,
) -> vitrio.data.DataLoader:
	"""Make the loader of the batches of images.

	A batch also holds the elements of each of `columns` for its
	particles.
	"""
	dataset = vitrio.data.Dataset({
		"image": vitrio.data.ImageSource(
			vitrio.data.parse_locations(particles["rlnImageName"], root=root),
			data_type=REAL,
		),
		**columns,
	})
	stacks = particles["rlnImageName"].str.partition("@")[2].nunique()
	return vitrio.data.DataLoader(
		dataset,
		batch_size=arguments.batch_size,
		loader=vio.loader(
			cache=stacks, executor=vio.ThreadPoolExecutor(arguments.io_threads)
		),
		prefetch=arguments.prefetch,
	)


def write_particles(
	particles, optics, poses: Poses, pixel_size: float, output: Path
) -> None:
	"""Write the particles with the poses found for them."""
	rot, tilt, psi = euler_angles(poses.matrices)
	particles = particles.copy()
	particles["rlnAngleRot"] = rot
	particles["rlnAngleTilt"] = tilt
	particles["rlnAnglePsi"] = psi
	columns = origin_columns(particles)
	unit = pixel_size if columns[0].endswith("Angst") else 1.0
	particles[columns[0]] = poses.origins[:, 0] * unit
	particles[columns[1]] = poses.origins[:, 1] * unit
	particles["rlnMaxValueProbDistribution"] = poses.probabilities
	particles["rlnNrOfSignificantSamples"] = poses.significant
	starfile.write(
		{"optics": optics.reset_index(), "particles": particles}, output
	)


def read_model(
	path: Path, signal: np.ndarray, imaging: Imaging, groups: Groups
) -> Model:
	"""Read what a previous iteration found, from the tables of a RELION model.

	The noise spectrum, how much the particles weighed against the prior
	and the scale of each group the model names. Another group has a scale
	of 1. `write_model` tells the units.
	"""
	tables = starfile.read(path, always_dict=True)
	general = tables["model_general"]
	size = imaging.size
	pixel_size = float(general["rlnPixelSize"])
	if int(general["rlnOriginalImageSize"]) != size or not math.isclose(
		pixel_size, imaging.pixel_size, rel_tol=1e-4
	):
		message = (
			f"The model {path} is of images of "
			f"{general['rlnOriginalImageSize']} px at {pixel_size} A, and "
			f"the particles have {size} px at {imaging.pixel_size} A"
		)
		raise SystemExit(message)

	noise, weighed = tables["model_optics_group_1"], tables["model_class_1"]
	variance = np.zeros(size // 2 + 1)
	variance[noise["rlnSpectralIndex"]] = noise["rlnSigma2Noise"] * 2 * size**4
	data_vs_prior = np.zeros(size // 2 + 1)
	data_vs_prior[weighed["rlnSpectralIndex"]] = weighed["rlnSsnrMap"]
	known = tables["model_groups"]
	scale_of = dict(zip(
		known["rlnGroupName"].astype(str), known["rlnGroupScaleCorrection"],
		strict=True,
	))
	return Model(
		variance=replace_negatives(variance),
		signal=signal,
		data_vs_prior=data_vs_prior,
		scales=np.array([scale_of.get(name, 1.0) for name in groups.names]),
	)


def sample_shells(profile: np.ndarray, size: int) -> np.ndarray:
	"""Read a value per shell of the padded spectrum at the shells of an image.

	A shell of an image is the shell of the padded spectrum at the same
	frequency.
	"""
	big = 2 * (len(profile) - 1)
	return np.interp(
		np.arange(size // 2 + 1) * big / size, np.arange(len(profile)), profile
	)


def write_model(run: Run, spectra: Spectra, output: Path) -> None:
	"""Write the spectra of an iteration in the tables of a RELION model.

	RELION holds the variance of each of the two components of a frequency
	of a transform divided by the number of pixels, which is the mean
	squared amplitude here over twice the fourth power of the size.
	"""
	size, pixel_size = run.imaging.size, run.imaging.pixel_size
	unit = 2 * size**4
	shells = np.arange(size // 2 + 1)
	frequency = shells / (size * pixel_size)
	with np.errstate(divide="ignore"):
		period = np.where(shells > 0, 1 / frequency, UNDEFINED_RESOLUTION)
	big = 2 * (len(run.model.signal) - 1)
	general = {
		"rlnOriginalImageSize": size,
		"rlnPixelSize": pixel_size,
		"rlnPaddingFactor": big / size,
		"rlnNrGroups": len(run.groups.names),
		"rlnTau2FudgeFactor": run.fudge,
	}
	signal = pd.DataFrame({
		"rlnSpectralIndex": shells,
		"rlnResolution": frequency,
		"rlnAngstromResolution": period,
		"rlnSsnrMap": sample_shells(spectra.data_vs_prior, size),
		"rlnReferenceTau2": sample_shells(run.model.signal, size) / unit,
	})
	groups = pd.DataFrame({
		"rlnGroupNumber": np.arange(len(run.groups.names)) + 1,
		"rlnGroupName": run.groups.names,
		"rlnGroupNrParticles": run.groups.sizes,
		"rlnGroupScaleCorrection": spectra.scales,
	})
	noise = pd.DataFrame({
		"rlnSpectralIndex": shells,
		"rlnResolution": frequency,
		"rlnSigma2Noise": spectra.variance / unit,
	})
	starfile.write(
		{
			"model_general": general,
			"model_class_1": signal,
			"model_groups": groups,
			"model_optics_group_1": noise,
		},
		output,
		float_format="%.6g",
	)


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


def make_orientations(step: float) -> np.ndarray:
	"""Make the 3x4 transforms of a global search, without translation.

	The viewing directions are a Fibonacci lattice of about one direction
	per `step` squared, and each one takes every in-plane angle `step`
	apart.
	"""
	directions = max(round(4 * math.pi / math.radians(step) ** 2), 1)
	in_plane = max(round(360 / step), 1)
	index = np.arange(directions) + 0.5
	tilt = np.degrees(np.arccos(1 - 2 * index / directions))
	rot = np.degrees(index * GOLDEN_ANGLE) % 360
	psi = np.arange(in_plane) * 360 / in_plane
	transforms = np.zeros((directions * in_plane, 3, 4), dtype=REAL)
	transforms[:, :, :3] = euler_matrices(
		np.repeat(rot, in_plane), np.repeat(tilt, in_plane),
		np.tile(psi, directions)
	)
	return transforms


def make_shifts(step: float, reach: float) -> np.ndarray:
	"""Make the shifts (x, y) on a grid, up to a distance from no shift."""
	count = math.floor(reach / step)
	axis = np.arange(-count, count + 1) * step
	x, y = np.meshgrid(axis, axis)
	inside = np.hypot(x, y) <= reach
	return np.stack([x[inside], y[inside]], axis=-1).astype(REAL)


def make_child_rotations(step: float) -> np.ndarray:
	"""Make the eight rotations that refine an orientation of the search.

	They turn by a quarter of the step, one way or the other, about each
	axis of the image: two about the viewing direction and four that tilt
	it.
	"""
	quarter = math.radians(step) / 4
	rotations = []
	for signs in np.ndindex(2, 2, 2):
		vector = quarter * (2 * np.array(signs) - 1.0)
		angle = np.linalg.norm(vector)
		x, y, z = vector / angle
		cross = np.array([[0, -z, y], [z, 0, -x], [-y, x, 0]])
		rotations.append(
			np.eye(3) + math.sin(angle) * cross
			+ (1 - math.cos(angle)) * cross @ cross
		)
	return np.stack(rotations).astype(REAL)


def make_child_shifts(step: float) -> np.ndarray:
	"""Make the four shifts that refine a shift of the search."""
	quarter = step / 4
	return np.array(
		[[x, y] for x in (-quarter, quarter) for y in (-quarter, quarter)],
		dtype=REAL,
	)


# -- Expectation and maximization -----------------------------------------

@dataclasses.dataclass(frozen=True)
class Imaging:
	"""What the particles of a run share."""

	size: int
	pixel_size: float
	optics: rexlib.em.CtfOptics
	window: rexlib.em.GriddingWindow


@dataclasses.dataclass(frozen=True)
class Search:
	"""The hypotheses every particle is scored at.

	`matrices` are the transforms of the orientations and `shifts` the
	shifts, both for the full size of the images. `size` is the size the
	coarse pass compares at, with its `transforms`, its `offsets` and its
	`pixel_size`. `shells` and `coarse_shells` tell which frequency shells
	each pass compares. `measured` is 1 for the shells the noise is
	measured against the projections at, those of the fine pass and shell
	0, and 0 for the rest. `child_rotations` and
	`child_shifts` refine a hypothesis of the coarse pass, and at most
	`candidates` of them are refined for a particle, those that hold the
	posterior probability `mass`.
	"""

	matrices: rexlib.Array
	shifts: rexlib.Array
	size: int
	transforms: rexlib.Array
	offsets: rexlib.Array
	pixel_size: float
	shells: rexlib.Array
	coarse_shells: rexlib.Array
	measured: rexlib.Array
	child_rotations: rexlib.Array
	child_shifts: rexlib.Array
	candidates: int
	mass: float


@dataclasses.dataclass(frozen=True)
class Groups:
	"""The groups of particles that get a scale each.

	`names` names each group, `sizes` counts its particles and `index`
	tells the group of each particle.
	"""

	names: list[str]
	sizes: np.ndarray
	index: np.ndarray


@dataclasses.dataclass(frozen=True)
class Model:
	"""What an iteration starts from besides the reference.

	`variance` is the mean of the squared amplitudes of the noise over
	each frequency shell of the spectrum of a particle. `signal` is the
	mean of the squared amplitudes of the reference over each frequency
	shell of its padded spectrum. `data_vs_prior` tells how much the
	particles weigh against the prior in each frequency shell of an image.
	`scales` holds the scale of each group: its particles are that many
	times their projections.
	"""

	variance: np.ndarray
	signal: np.ndarray
	data_vs_prior: np.ndarray
	scales: np.ndarray


@dataclasses.dataclass(frozen=True)
class Run:
	"""What the batches of an iteration share.

	`fudge` multiplies the signal of the model in the prior of the next
	map.
	"""

	imaging: Imaging
	search: Search
	model: Model
	groups: Groups
	fudge: float


@dataclasses.dataclass(frozen=True)
class Children:
	"""The hypotheses of the fine pass of a batch of particles.

	`transforms` has the shape (particles, candidates, rotations, 1, 3, 4)
	and `shifts` (particles, candidates, 1, shifts, 2). `prior` is 0 for
	the children of a candidate that is refined and minus infinity for the
	others, and `significant` counts the candidates refined for each
	particle.
	"""

	transforms: rexlib.Array
	shifts: rexlib.Array
	prior: rexlib.Array
	significant: rexlib.Array


@dataclasses.dataclass(frozen=True)
class Poses:
	"""What is found for each particle.

	The matrix and the origin, in pixels, of its best hypothesis, the
	posterior probability of that hypothesis and the number of hypotheses
	of the coarse pass that were refined.
	"""

	matrices: np.ndarray
	origins: np.ndarray
	probabilities: np.ndarray
	significant: np.ndarray


@dataclasses.dataclass(frozen=True)
class Accumulators:
	"""The sums of an iteration.

	`numerator` and `denominator` are the half spectra the next map is the
	quotient of. `residual` adds up, for each frequency shell, the squared
	differences between the particles and their projections.
	`signal_product` adds up, for each group, the products of its
	particles and their projections, and `reference_power` the power of
	the projections.
	"""

	numerator: rexlib.Array
	denominator: rexlib.Array
	residual: np.ndarray
	signal_product: np.ndarray
	reference_power: np.ndarray


@dataclasses.dataclass(frozen=True)
class Correlation:
	"""The sums of `correlate_ctf_slices` for a batch of particles.

	`cross` and `power` have the shape (particles, shells).
	"""

	cross: rexlib.Array
	power: rexlib.Array


@dataclasses.dataclass(frozen=True)
class Spectra:
	"""What an iteration finds besides the poses and the map.

	`variance` is the mean of the squared amplitudes of the noise over
	each frequency shell of the spectrum of a particle. `data_vs_prior`
	tells how much the particles weigh against the prior in each
	frequency shell of the padded spectrum of the map. `scales` holds the
	scale of each group.
	"""

	variance: np.ndarray
	data_vs_prior: np.ndarray
	scales: np.ndarray


def scalar(value: float, data_type: type = REAL) -> rexlib.Array:
	"""Make an array of one element, to compute with."""
	return rexlib.from_dlpack(np.array([value], dtype=data_type))


def make_window(name: str) -> rexlib.em.GriddingWindow:
	"""Make the gridding window that a name of the command line names."""
	if name == "nearest":
		return rexlib.em.GriddingWindow.nearest()
	if name == "linear":
		return rexlib.em.GriddingWindow.linear()
	return rexlib.em.GriddingWindow.kaiser_bessel(half_width=2.0, shape=9.0)


def last_shell(size: int, pixel_size: float, resolution: float | None) -> int:
	"""Get the last frequency shell below a resolution and Nyquist."""
	nyquist = (size - 1) // 2
	if resolution is None:
		return nyquist
	return min(math.floor(size * pixel_size / resolution), nyquist)


def select_shells(size: int, last: int) -> np.ndarray:
	"""Make 1 for the shells from 1 to the last one, and 0 for the rest.

	Shell 0 is left out, as in RELION: the mean of an image says nothing
	about its orientation.
	"""
	shells = np.zeros(size // 2 + 1, dtype=REAL)
	shells[1:last + 1] = 1
	return shells


def make_reference(path: Path, imaging: Imaging, big: int) -> rexlib.Array:
	"""Read a map and make the half spectrum of its padded volume.

	`match_ctf_slices` interpolates the spectrum with the gridding window,
	which multiplies the volume by the transform of the window. The map is
	divided by it first.
	"""
	size = imaging.size
	volume = np.asarray(vio.read(str(path), data_type=REAL))
	if volume.shape != (size,) * 3:
		message = (
			f"The reference has the shape {volume.shape}, "
			f"and the particles a box of {size} px"
		)
		raise SystemExit(message)

	corrected = rexlib.em.correct_gridding_3d(
		rexlib.from_dlpack(volume), imaging.window, big
	)
	padded = np.zeros((big,) * 3, dtype=REAL)
	start = big // 2 - size // 2
	box = (slice(start, start + size),) * 3
	padded[box] = np.asarray(corrected)
	return rexlib.rfft3(rexlib.from_dlpack(padded))


def make_search(arguments: argparse.Namespace, imaging: Imaging) -> Search:
	"""Make the hypotheses of the search the command line asks for.

	The coarse pass compares images cropped in Fourier space to the
	smallest even size that holds its shells. A frequency of the cropped
	image is the same frequency of the image, so a transform, a shift and
	the pixel size are scaled by the ratio of the sizes. The centres of
	the two sizes differ by a constant, which the shifts take.
	"""
	size, pixel_size = imaging.size, imaging.pixel_size
	last = last_shell(size, pixel_size, arguments.max_resolution)
	coarse_resolution = arguments.coarse_resolution
	if coarse_resolution is None and arguments.max_resolution is not None:
		coarse_resolution = 2 * arguments.max_resolution
	if coarse_resolution is None:
		coarse_resolution = 4 * pixel_size
	coarse_last = min(last_shell(size, pixel_size, coarse_resolution), last)
	coarse_size = min(2 * (coarse_last + 1), size)
	scale = coarse_size / size

	matrices = make_orientations(arguments.angular_step)
	shifts = make_shifts(arguments.offset_step, arguments.offset_range)
	centre = (size // 2) * scale - coarse_size // 2
	zero = scalar(0)
	return Search(
		matrices=rexlib.from_dlpack(matrices),
		shifts=rexlib.from_dlpack(shifts),
		size=coarse_size,
		transforms=rexlib.from_dlpack(
			(matrices * scale).astype(REAL)[:, None]
		),
		offsets=rexlib.from_dlpack((shifts * scale + centre).astype(REAL)),
		pixel_size=pixel_size / scale,
		shells=rexlib.greater(
			rexlib.from_dlpack(select_shells(size, last)), zero
		),
		coarse_shells=rexlib.greater(
			rexlib.from_dlpack(select_shells(size, coarse_last)), zero
		),
		measured=rexlib.from_dlpack(
			(np.arange(size // 2 + 1) <= last).astype(REAL)
		),
		child_rotations=rexlib.from_dlpack(
			make_child_rotations(arguments.angular_step)[:, None]
		),
		child_shifts=rexlib.from_dlpack(
			make_child_shifts(arguments.offset_step)
		),
		candidates=min(arguments.candidates, len(matrices) * len(shifts)),
		mass=arguments.mass,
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


def measure_signal(reference: rexlib.Array) -> np.ndarray:
	"""Get the mean power of a reference in each shell of its spectrum."""
	power = rexlib.square(rexlib.abs(reference))
	return np.asarray(
		rexlib.em.half_spectrum_radial_average_3d(power), dtype=np.float64
	)


def estimate_noise(
	batches: vitrio.data.DataLoader, count: int
) -> np.ndarray:
	"""Estimate the variance of the noise from the particles alone.

	RELION's first estimate: the mean over the particles of the power of
	each shell, minus the power of the mean of the particles. The particles
	are taken as they are read, not centred. What they hold of the signal
	beyond their mean counts as noise.
	"""
	power = None
	total = None
	for images in batches:
		spectra = rexlib.rfft2(rexlib.from_dlpack(images["image"]))
		shells = rexlib.sum(
			rexlib.em.half_spectrum_radial_average_2d(
				rexlib.square(rexlib.abs(spectra))
			),
			axes=(0,),
		)
		part = rexlib.sum(spectra, axes=(0,))
		power = shells if power is None else power + shells
		total = part if total is None else total + part

	mean = np.abs(np.asarray(total) / count) ** 2
	of_mean = rexlib.em.half_spectrum_radial_average_2d(
		rexlib.from_dlpack(mean.astype(REAL))
	)
	variance = (
		np.asarray(power, dtype=np.float64) / count - np.asarray(of_mean)
	)
	return replace_negatives(variance)


def weigh_shells(variance: np.ndarray) -> rexlib.Array:
	"""Make the weight of each frequency shell from the variance of its noise.

	One over twice the variance: the scores add over the whole spectrum,
	which holds every independent frequency twice.
	"""
	return rexlib.from_dlpack((0.5 / variance).astype(REAL))


@dataclasses.dataclass(frozen=True)
class Batch:
	"""The particles of a batch, in Fourier space.

	`spectra` are the centred half spectra, divided by the scale of each
	particle, and `ctf` the CTF parameters. `weights` has the shape
	(particles, shells) and holds the weight of each frequency shell,
	multiplied by the scale of the particle squared. `scale` has the
	shape (particles, 1).
	"""

	spectra: rexlib.Array
	ctf: rexlib.Array
	weights: rexlib.Array
	scale: rexlib.Array


def make_batch(images: dict, weights: rexlib.Array) -> Batch:
	"""Take the particles of a batch to Fourier space.

	A particle is moved by its origin. It is also divided by its scale,
	and its shells weigh the scale squared more: the same as multiplying
	its projections by the scale.
	"""
	scale = rexlib.from_dlpack(images["scale"])
	count = scale.shape[0]
	scaled = rexlib.from_dlpack(images["image"]) / rexlib.reshape(
		scale, (count, 1, 1)
	)
	return Batch(
		spectra=rexlib.em.translate_half_spectrum_2d(
			rexlib.rfft2(scaled), rexlib.from_dlpack(images["origin"])
		),
		ctf=rexlib.from_dlpack(images["ctf"]),
		weights=weights * rexlib.square(scale),
		scale=scale,
	)


def match_coarse(
	batch: Batch, reference: rexlib.Array, run: Run
) -> rexlib.Array:
	"""Score every particle at every orientation and shift of the search.

	The result has the shape (particles, orientations, shifts). Only the
	transforms change along the orientations, so a slice of the reference
	is extracted once for all the particles and shifts.
	"""
	search, imaging = run.search, run.imaging
	count = batch.spectra.shape[0]
	cropped = rexlib.em.resize_half_spectrum_2d(batch.spectra, search.size)
	weights = rexlib.where(search.coarse_shells, batch.weights, scalar(0))
	prior = np.zeros(
		(count, search.matrices.shape[0], search.shifts.shape[0]), dtype=REAL
	)
	each_particle = (slice(None), None, None)
	return rexlib.em.match_ctf_slices(
		rexlib.from_dlpack(prior),
		rexlib.subarray(cropped, each_particle),
		reference,
		search.transforms,
		search.offsets,
		rexlib.subarray(batch.ctf, each_particle),
		rexlib.subarray(
			weights, (*each_particle, slice(0, search.size // 2 + 1))
		),
		imaging.window,
		imaging.optics,
		search.pixel_size,
	)


def refine_candidates(scores: rexlib.Array, search: Search) -> Children:
	"""Make the hypotheses of the fine pass from the scores of the coarse one.

	The best hypotheses of each particle are its candidates, in decreasing
	order of posterior probability. A candidate is refined while the ones
	before it hold less than the mass asked for. The scores of a particle
	are flattened, so the position of a candidate holds its orientation in
	the quotient by the number of shifts and its shift in the remainder.
	"""
	count, orientations, shifts = scores.shape
	table = rexlib.reshape(scores, (count, orientations * shifts))
	evidence = rexlib.logsumexp(table, axes=(1,), keep_dimensions=True)
	best, position = rexlib.top_k(table, search.candidates, 1)
	probability = rexlib.exp(best - evidence)
	before = rexlib.cumulative_sum(probability, 1) - probability
	refined = rexlib.less(before, scalar(search.mass))

	orientation, shift = rexlib.divmod(position, scalar(shifts, np.int64))
	each_candidate = (count, search.candidates)
	matrices = rexlib.take_along_axis(
		rexlib.subarray(search.matrices, None),
		rexlib.reshape(orientation, (*each_candidate, 1, 1)),
		1,
	)
	moves = rexlib.take_along_axis(
		rexlib.subarray(search.shifts, None),
		rexlib.reshape(shift, (*each_candidate, 1)),
		1,
	)

	rotations = search.child_rotations.shape[0]
	moves_of_child = search.child_shifts.shape[0]
	prior = rexlib.where(
		rexlib.reshape(refined, (*each_candidate, 1, 1)),
		scalar(0), scalar(-math.inf),
	)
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
			prior, (*each_candidate, rotations, moves_of_child)
		),
		significant=rexlib.count_nonzero(refined, axes=(1,)),
	)


def match_fine(
	batch: Batch, reference: rexlib.Array, children: Children, run: Run
) -> rexlib.Array:
	"""Get the posterior probability of every hypothesis of the fine pass.

	The result has the shape (particles, candidates, rotations, shifts)
	and adds up to 1 for each particle. A hypothesis whose prior is minus
	infinity is not scored and has a probability of 0.
	"""
	search, imaging = run.search, run.imaging
	each_particle = (slice(None), None, None, None)
	weights = rexlib.where(search.shells, batch.weights, scalar(0))
	scores = rexlib.em.match_ctf_slices(
		children.prior,
		rexlib.subarray(batch.spectra, each_particle),
		reference,
		children.transforms,
		children.shifts,
		rexlib.subarray(batch.ctf, each_particle),
		rexlib.subarray(weights, each_particle),
		imaging.window,
		imaging.optics,
		imaging.pixel_size,
	)
	return rexlib.softmax(scores, axes=(1, 2, 3))


def pick_best(posterior: rexlib.Array, children: Children) -> Poses:
	"""Pick the most probable hypothesis of each particle.

	The origins of the result are the shifts of the hypotheses. The
	position of a hypothesis among those of its particle holds its
	candidate, its rotation and its shift, in that order.
	"""
	count, candidates, rotations, shifts = posterior.shape
	hypotheses = candidates * rotations * shifts
	probability, position = rexlib.top_k(
		rexlib.reshape(posterior, (count, hypotheses)), 1, 1
	)
	shift_count = scalar(shifts, np.int64)
	rotation, shift = rexlib.divmod(position, shift_count)
	candidate = rexlib.floor_divide(rotation, scalar(rotations, np.int64))
	matrices = rexlib.take_along_axis(
		rexlib.reshape(
			children.transforms, (count, candidates * rotations, 3, 4)
		),
		rexlib.reshape(rotation, (count, 1, 1, 1)),
		1,
	)
	moves = rexlib.take_along_axis(
		rexlib.reshape(children.shifts, (count, candidates * shifts, 2)),
		rexlib.reshape(candidate * shift_count + shift, (count, 1, 1)),
		1,
	)
	return Poses(
		matrices=np.asarray(matrices)[:, 0, :, :3],
		origins=np.asarray(moves)[:, 0],
		probabilities=np.asarray(probability)[:, 0],
		significant=np.asarray(children.significant),
	)


def insert(
	batch: Batch,
	children: Children,
	posterior: rexlib.Array,
	sums: Accumulators,
	run: Run,
) -> None:
	"""Add a batch to the sums of the next map, at every hypothesis.

	A particle goes in once for each hypothesis of its fine pass, weighted
	by the posterior probability of the hypothesis. A hypothesis whose
	probability is 0 adds nothing and is not read. The shells weigh one
	over their variance.
	"""
	search, imaging = run.search, run.imaging
	each_particle = (slice(None), None, None, None)
	weights = rexlib.where(
		search.shells, batch.weights * scalar(2), scalar(0)
	)
	rexlib.em.insert_ctf_slices(
		sums.numerator,
		sums.denominator,
		rexlib.subarray(batch.spectra, each_particle),
		children.transforms,
		rexlib.subarray(batch.ctf, each_particle),
		rexlib.subarray(weights, each_particle),
		imaging.window,
		imaging.optics,
		imaging.pixel_size,
		shifts=children.shifts,
		weights=posterior,
		numerator_out=sums.numerator,
		denominator_out=sums.denominator,
	)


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


def correlate(
	batch: Batch,
	reference: rexlib.Array,
	children: Children,
	run: Run,
	posterior: rexlib.Array,
) -> Correlation:
	"""Correlate each particle with its projections, shell by shell.

	The sums add over the hypotheses of the fine pass of a particle,
	weighted by their posterior probabilities. A hypothesis whose
	probability is 0 adds nothing and is not read. The shells weigh the
	scale of the particle squared, as wherever its spectrum is compared.
	"""
	search, imaging = run.search, run.imaging
	count, shells = batch.spectra.shape[0], imaging.size // 2 + 1
	each_particle = (slice(None), None, None, None)
	weights = search.measured * rexlib.square(batch.scale)
	sums = np.zeros((2, count, 1, 1, 1, shells), dtype=REAL)
	cross, power = rexlib.em.correlate_ctf_slices(
		rexlib.from_dlpack(sums[0]),
		rexlib.from_dlpack(sums[1]),
		rexlib.subarray(batch.spectra, each_particle),
		reference,
		children.transforms,
		children.shifts,
		rexlib.subarray(batch.ctf, each_particle),
		posterior,
		rexlib.subarray(weights, each_particle),
		imaging.window,
		imaging.optics,
		imaging.pixel_size,
	)
	return Correlation(
		cross=rexlib.reshape(cross, (count, shells)),
		power=rexlib.reshape(power, (count, shells)),
	)


def measure_residual(
	batch: Batch, correlation: Correlation, frequencies: rexlib.Array
) -> np.ndarray:
	"""Add up the squared differences of a batch, for each frequency shell.

	The squared difference between a particle and a projection is the
	power of the particle, minus twice their product, plus the power of
	the projection. The last two come weighted and added over the
	hypotheses of the particle, whose probabilities add up to 1. Beyond
	the last shell measured the difference is the power of the particle, as
	in RELION. The scale squared takes the three terms from the particle
	over its scale to the particle itself.
	"""
	power = rexlib.em.half_spectrum_radial_average_2d(
		rexlib.square(rexlib.abs(batch.spectra))
	)
	residual = (
		power * frequencies * rexlib.square(batch.scale)
		- correlation.cross * scalar(2)
		+ correlation.power
	)
	return np.asarray(rexlib.sum(residual, axes=(0,)), dtype=np.float64)


def add_scale_sums(
	batch: Batch,
	correlation: Correlation,
	selected: rexlib.Array,
	group: np.ndarray,
	sums: Accumulators,
) -> None:
	"""Add the correlation of a batch to the sums of its groups.

	Each particle adds to its group, over the selected shells alone, which
	hold 1 against the 0 of the rest. The correlation comes with the scale
	of the particle in it, once in the product and twice in the power,
	and is divided by it: the sums are of the projections as they are.
	"""
	scale = batch.scale
	product = rexlib.sum(correlation.cross * selected / scale, axes=(1,))
	power = rexlib.sum(
		correlation.power * selected / rexlib.square(scale), axes=(1,)
	)
	np.add.at(sums.signal_product, group, np.asarray(product))
	np.add.at(sums.reference_power, group, np.asarray(power))


def estimate_scales(sums: Accumulators, groups: Groups) -> np.ndarray:
	"""Estimate the scale of each group of particles against the reference.

	The scale that brings the projections closest to the particles of a
	group is the sum of their products over the power of the projections.
	As RELION, a scale is kept within 5 times the median, and the scales
	are divided by their mean over the particles.
	"""
	product, power = sums.signal_product, sums.reference_power
	measured = power > 0
	scales = np.where(measured, product / np.where(measured, power, 1), 1.0)
	median = np.sort(scales)[len(scales) // 2]
	scales = np.clip(scales, median / WIDEST_SCALE, median * WIDEST_SCALE)
	return scales * groups.sizes.sum() / (groups.sizes * scales).sum()


def predict_data_vs_prior(
	variance: np.ndarray, signal: np.ndarray, size: int, strength: float
) -> np.ndarray:
	"""Predict how much the particles weigh against the prior in each shell.

	RELION's guess before its first iteration, for the shells of an image:
	the particles over the variance of the noise, shared among the 2 s
	directions of the shell s, times the signal and its fudge factor.
	`strength` is the number of particles times the fudge factor.
	"""
	directions = np.maximum(2 * np.arange(len(variance)), 1)
	return strength * sample_shells(signal, size) / (variance * directions)


def weigh_data_against_prior(sums: Accumulators, run: Run) -> np.ndarray:
	"""Tell how much the particles weigh against the prior in each shell.

	RELION's data versus prior: the mean of the denominator over a shell
	of the padded spectrum, over what the prior would add to it.
	"""
	big = sums.denominator.shape[0]
	data = np.asarray(
		rexlib.em.half_spectrum_radial_average_3d(sums.denominator),
		dtype=np.float64,
	)
	return data * spread_signal(run, big)


def spread_signal(run: Run, big: int) -> np.ndarray:
	"""Make the signal a voxel of the padded spectrum is expected to hold.

	As RELION, the signal of the model is multiplied by the fudge factor
	and by the padding cubed, since a voxel of the padded spectrum receives
	that much less of each particle.
	"""
	return run.model.signal * run.fudge * (big / run.imaging.size) ** 3


def make_prior(run: Run, big: int) -> np.ndarray:
	"""Make what the prior of the map adds to each shell of the denominator.

	The map that is most probable under Gaussian noise and a Gaussian
	prior divides by the denominator plus one over the signal. The first
	shells get no prior, as in RELION. A shell without signal gets
	infinity, which leaves it empty.
	"""
	with np.errstate(divide="ignore"):
		prior = 1 / spread_signal(run, big)
	shells = np.floor(np.arange(len(prior)) * run.imaging.size / big + 0.5)
	prior[shells < FIRST_PRIOR_SHELL] = 0
	return prior.astype(REAL)


def finish(sums: Accumulators, run: Run) -> rexlib.Array:
	"""Divide, go back to real space, crop and correct for the window.

	The divisor is the denominator plus the prior, and at least a
	thousandth of its mean over the shell.
	"""
	numerator, denominator = sums.numerator, sums.denominator
	imaging = run.imaging
	big = numerator.shape[0]
	thousandth, zero, one = (scalar(value) for value in (1e-3, 0, 1))
	prior = rexlib.em.radial_half_spectrum_3d(
		rexlib.from_dlpack(make_prior(run, big)), big
	)
	weights = rexlib.add(denominator, prior, out=prior)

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

	volume = rexlib.irfft3(numerator, big)
	start = big // 2 - imaging.size // 2
	box = rexlib.subarray(
		volume, (slice(start, start + imaging.size),) * 3
	)
	return rexlib.em.correct_gridding_3d(box, imaging.window, big)


def gather(poses: list[Poses]) -> Poses:
	"""Put the poses of the batches together."""
	return Poses(*(
		np.concatenate([getattr(part, field.name) for part in poses])
		for field in dataclasses.fields(Poses)
	))


def iterate(
	batches: vitrio.data.DataLoader,
	reference: rexlib.Array,
	sums: Accumulators,
	run: Run,
	total: int,
) -> Poses:
	"""Find the pose of every particle and add it to the sums of the next map.

	A particle is moved by its origin first, so the shifts of the search
	are the same for all of them, and its new origin is the old one minus
	the shift found.
	"""
	stages = ("wait", "fft", "coarse", "fine", "insert", "correlate")
	timings = dict.fromkeys(stages, 0.0)
	poses = []
	started = time.perf_counter()
	progress = tqdm(
		total=total, unit="particle", unit_scale=True,
		desc="Aligning", smoothing=0.1,
	)
	with progress:
		weights = weigh_shells(run.model.variance)
		frequencies = rexlib.from_dlpack(
			count_frequencies(run.imaging.size).astype(REAL)
		)
		selected = rexlib.from_dlpack(
			(run.model.data_vs_prior > SCALED_DATA_VS_PRIOR).astype(REAL)
		)
		iterator = iter(batches)
		while True:
			begin = time.perf_counter()
			images = next(iterator, None)
			timings["wait"] += time.perf_counter() - begin
			if images is None:
				break

			begin = time.perf_counter()
			batch = make_batch(images, weights)
			timings["fft"] += time.perf_counter() - begin

			begin = time.perf_counter()
			scores = match_coarse(batch, reference, run)
			children = refine_candidates(scores, run.search)
			timings["coarse"] += time.perf_counter() - begin

			begin = time.perf_counter()
			posterior = match_fine(batch, reference, children, run)
			best = pick_best(posterior, children)
			timings["fine"] += time.perf_counter() - begin

			begin = time.perf_counter()
			insert(batch, children, posterior, sums, run)
			timings["insert"] += time.perf_counter() - begin

			begin = time.perf_counter()
			correlation = correlate(batch, reference, children, run, posterior)
			sums.residual[:] += measure_residual(
				batch, correlation, frequencies
			)
			add_scale_sums(
				batch, correlation, selected, images["group"], sums
			)
			timings["correlate"] += time.perf_counter() - begin

			poses.append(dataclasses.replace(
				best, origins=images["origin"] - best.origins
			))
			progress.update(len(images["image"]))

	total_time = time.perf_counter() - started
	print(
		f"{total} particles in {total_time:.1f} s: "
		f"waiting for reads {timings['wait']:.1f} s, "
		f"FFT {timings['fft']:.1f} s, coarse pass {timings['coarse']:.1f} s, "
		f"fine pass {timings['fine']:.1f} s, "
		f"insertion {timings['insert']:.1f} s, "
		f"correlation {timings['correlate']:.1f} s"
	)
	return gather(poses)


def make_imaging(particles, optics, window: str) -> Imaging:
	"""Gather what the particles share, from the optics group of the first."""
	group = optics.loc[particles["rlnOpticsGroup"].iloc[0]]
	return Imaging(
		size=int(group["rlnImageSize"]),
		pixel_size=float(group["rlnImagePixelSize"]),
		optics=rexlib.em.CtfOptics(
			float(group["rlnVoltage"]),
			float(group["rlnSphericalAberration"]),
			float(group["rlnAmplitudeContrast"]),
		),
		window=make_window(window),
	)


def make_sums(big: int, run: Run) -> Accumulators:
	"""Make the sums of an iteration, all of them 0."""
	shape = (big, big, big // 2 + 1)
	groups = len(run.groups.names)
	return Accumulators(
		numerator=rexlib.from_dlpack(np.zeros(shape, dtype=COMPLEX)),
		denominator=rexlib.from_dlpack(np.zeros(shape, dtype=REAL)),
		residual=np.zeros(run.imaging.size // 2 + 1),
		signal_product=np.zeros(groups),
		reference_power=np.zeros(groups),
	)


def summarize(sums: Accumulators, run: Run) -> Spectra:
	"""Turn the sums of an iteration into its spectra and scales.

	The variance of the noise in a shell is the mean of the squared
	differences over the particles and the frequencies of the shell.
	"""
	count = run.groups.sizes.sum()
	frequencies = count_frequencies(run.imaging.size)
	return Spectra(
		variance=replace_negatives(sums.residual / (count * frequencies)),
		data_vs_prior=weigh_data_against_prior(sums, run),
		scales=estimate_scales(sums, run.groups),
	)


def main() -> None:
	"""Run the iteration the command line names."""
	arguments = parse_arguments()
	particles, optics = read_particles(
		arguments.star, arguments.subset, arguments.limit
	)
	imaging = make_imaging(particles, optics, arguments.window)
	big = round(arguments.pad * imaging.size / 2) * 2
	root = arguments.root
	if root is None:
		root = arguments.star.parent
	cpu = rexlib.cpu.create_cpu_device_session(arguments.threads)

	with rexlib.device(cpu):
		reference = make_reference(arguments.reference, imaging, big)
		signal = measure_signal(reference)
		search = make_search(arguments, imaging)
	print(
		f"{len(particles)} particles of {imaging.size} px at "
		f"{imaging.pixel_size} A, compared at {search.size} px with "
		f"{search.matrices.shape[0]} orientations and "
		f"{search.shifts.shape[0]} shifts"
	)

	fudge = arguments.tau2_fudge
	groups = find_groups(particles)
	if arguments.previous_model is None:
		first = particles.iloc[:NOISE_PARTICLES]
		with rexlib.device(cpu):
			variance = estimate_noise(
				make_batches(first, {}, root, arguments), len(first)
			)
		print(f"Noise spectrum estimated from {len(first)} particles")
		model = Model(
			variance=variance,
			signal=signal,
			data_vs_prior=predict_data_vs_prior(
				variance, signal, imaging.size, len(particles) * fudge
			),
			scales=np.ones(len(groups.names)),
		)
	else:
		model = read_model(arguments.previous_model, signal, imaging, groups)
		print(f"Noise spectrum and scales of {arguments.previous_model}")
	run = Run(imaging, search, model, groups, fudge)

	columns = {
		"origin": make_origins(particles, imaging.pixel_size),
		"ctf": make_ctf(particles),
		"group": groups.index,
		"scale": model.scales[groups.index].astype(REAL)[:, None],
	}
	batches = make_batches(particles, columns, root, arguments)
	sums = make_sums(big, run)
	with rexlib.device(cpu):
		poses = iterate(batches, reference, sums, run, len(particles))
	write_particles(
		particles, optics, poses, imaging.pixel_size, arguments.output
	)
	print(f"Aligned particles written to {arguments.output}")

	with rexlib.device(cpu):
		spectra = summarize(sums, run)
		volume = np.asarray(finish(sums, run))
	vio.write_single(volume, arguments.volume)
	print(f"Map of {imaging.size} px written to {arguments.volume}")
	write_model(run, spectra, arguments.model)
	print(
		f"Model of {len(groups.names)} groups written to {arguments.model}"
	)


if __name__ == "__main__":
	main()
