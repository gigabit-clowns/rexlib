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
	their mean (`rexlib.em.half_spectrum_radial_power_2d`).
4. The spectra are cropped with `rexlib.em.resize_half_spectrum_2d`, and
	`rexlib.em.match_ctf_slices_likelihood` scores every particle at every
	orientation and shift of the search.
5. `rexlib.logsumexp`, `rexlib.top_k` and `rexlib.cumulative_sum` keep
	the hypotheses that hold nearly all the posterior probability of each
	particle, and `rexlib.take_along_axis` gathers their orientations and
	shifts.
6. Each one is refined into finer orientations and shifts, scored at the
	full size by `rexlib.em.match_ctf_slices_likelihood` and turned into
	posterior probabilities by `rexlib.softmax`.
7. `rexlib.em.insert_ctf_slices` adds every particle to a numerator and a
	denominator at each of its hypotheses, weighted by its probability.
8. The next map is the numerator over the denominator plus a prior, one
	over the power of the reference in each frequency shell
	(`rexlib.em.half_spectrum_radial_power_3d`), as in RELION.
9. `rexlib.em.correlate_ctf_slices` correlates every particle with its
	projections at the hypotheses of its fine pass, shell by shell. What
	is left of the particles is the noise spectrum of the next iteration,
	and the correlation over the power of the projections is the scale of
	each group of particles.

It runs on any device. The particles stream through three stages, each
batch of them under way while the batches before it are in the next stages:
`read_batches` reads them on vitrio's thread pool, `upload` copies them to
the device on a queue of its own, and `align` does steps 2, 4 to 7 and 9.
The last two only enqueue work. `complete` draws batches through the stages
and waits for the one `--in-flight` places behind the newest, which is all
that holds the host back. The sums and what is found for each particle stay
on the device until the last batch is done.

	python expectation_maximization.py particles.star reference.mrc \
		aligned.star volume.mrc model.star

The model written holds the noise spectrum and the scales found. Given to
the next run with `--previous-model`, they take the place of the first
estimate of the noise and of scales of 1.

With `--halves` the particles of each `rlnRandomSubset` go through steps 1
to 7 and 9 on their own, one half after the other, each with a reference,
sums and a model that the other half never meets. Then:

1. `--join-resolution` gives both halves the mean of their sums below a
	resolution.
2. Each half makes a map without a prior, and
	`rexlib.em.half_spectrum_radial_correlation_3d` correlates the two shell
	by shell, which measures the iteration.
3. Each half makes its next map as in step 8, with a prior that comes from
	that correlation in place of the power of the reference.

The files of the first half are named on the command line, with `half1` in
their names, and those of the second half have `half2` there:

	python expectation_maximization.py particles.star reference.mrc \
		aligned.star volume_half1.mrc model_half1.star --halves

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
GOLDEN_ANGLE = math.pi * (3 - math.sqrt(5))
NOISE_PARTICLES = 1000
FIRST_PRIOR_SHELL = 5
UNDEFINED_RESOLUTION = 999.0
SCALED_DATA_VS_PRIOR = 3.0
WIDEST_SCALE = 5.0
HALVES = (1, 2)
FIRST_HALF = "half1"
HALVES_SEED = 0
SMALLEST_CORRELATION = 0.001
LARGEST_CORRELATION = 0.999
RESOLVED_CORRELATION = 0.143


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
	parser.add_argument(
		"volume", type=Path,
		help="MRC file of the next map, that of the first half with --halves"
	)
	parser.add_argument(
		"model", type=Path,
		help="STAR file of the spectra found, in the tables of a RELION "
		"model, that of the first half with --halves"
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
	parts = parser.add_mutually_exclusive_group()
	parts.add_argument(
		"--subset", type=int, choices=HALVES, default=None,
		help="only the particles of this rlnRandomSubset"
	)
	parts.add_argument(
		"--halves", action="store_true",
		help="give the particles of each rlnRandomSubset a reference, a map "
		"and a model of their own, and take the prior from the correlation "
		f"of the two maps; a file with {FIRST_HALF} in its name is that of "
		"the first half"
	)
	parser.add_argument(
		"--join-resolution", type=float, default=None,
		help="with --halves, resolution up to which the halves share their "
		"sums, in angstroms (default: they share none)"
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
	if arguments.join_resolution is not None and not arguments.halves:
		parser.error("--join-resolution joins the halves of --halves")
	outputs = (arguments.volume, arguments.model)
	if arguments.halves and any(FIRST_HALF not in p.name for p in outputs):
		parser.error(
			f"with --halves the names of the map and of the model written "
			f"hold {FIRST_HALF}"
		)
	return arguments


@dataclasses.dataclass(frozen=True)
class Files:
	"""What an iteration against one reference reads and writes.

	The names of the images are relative to `root`. `previous_model` is None
	when there is none.
	"""

	root: Path
	reference: Path
	previous_model: Path | None
	volume: Path
	model: Path

	def of_half(self, half: int) -> Files:
		"""Name the files of a half from those of the first one.

		A file whose name does not tell the first half is read by both.
		"""
		def rename(path: Path | None) -> Path | None:
			if path is None:
				return None
			return path.with_name(path.name.replace(FIRST_HALF, f"half{half}"))

		return Files(
			root=self.root,
			reference=rename(self.reference),
			previous_model=rename(self.previous_model),
			volume=rename(self.volume),
			model=rename(self.model),
		)


# -- STAR file ------------------------------------------------------------

def read_particles(
	star: Path, subset: int | None, halves: bool, limit: int | None
):
	"""Read the particles and the optics groups of a RELION STAR file.

	With `halves` each particle is in one of the two.
	"""
	data = starfile.read(star, always_dict=True)
	particles = data["particles"]
	optics = data["optics"].set_index("rlnOpticsGroup")
	if halves and "rlnRandomSubset" not in particles:
		particles = particles.assign(
			rlnRandomSubset=draw_halves(len(particles))
		)
	if subset is not None:
		particles = particles[particles["rlnRandomSubset"] == subset]
	if limit is not None:
		particles = particles.iloc[:limit]
	if halves and set(particles["rlnRandomSubset"]) != set(HALVES):
		raise SystemExit(
			"rlnRandomSubset does not split the particles in halves 1 and 2"
		)
	return particles.reset_index(drop=True), optics


def draw_halves(count: int) -> np.ndarray:
	"""Draw the half of each particle, the same ones in every run.

	The halves have the same number of particles, or differ by one.
	"""
	halves = np.resize(HALVES, count)
	np.random.default_rng(HALVES_SEED).shuffle(halves)
	return halves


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


def locate_images(
	particles, root: Path, size: int
) -> vitrio.data.ImageSource:
	"""Locate the images of the particles, checking that they fit the box.

	A stack may declare its images as volumes of one section, which gives
	each a leading axis of extent 1.
	"""
	images = vitrio.data.ImageSource(
		vitrio.data.parse_locations(particles["rlnImageName"], root=root),
		data_type=np.float32,
	)
	if images.shape not in ((size, size), (1, size, size)):
		raise SystemExit(
			f"the images are of shape {images.shape}, and rlnImageSize "
			f"is {size}"
		)
	return images


def set_poses(particles, poses: Poses, pixel_size: float):
	"""Give the particles the poses found for them."""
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
	return particles


def write_particles(particles, optics, output: Path) -> None:
	"""Write the particles and their optics groups."""
	starfile.write(
		{"optics": optics.reset_index(), "particles": particles}, output
	)
	print(f"Aligned particles written to {output}")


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
	if spectra.correlation is not None:
		signal["rlnGoldStandardFsc"] = spectra.correlation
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
	print(f"Model of {len(run.groups.names)} groups written to {output}")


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
	"""Copy values of the host to the device of a context."""
	staging = rexlib.empty(
		list(values.shape), NUMERICAL_TYPES[values.dtype],
		affinity=HOST, context=context,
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
class Reference:
	"""The half spectrum of the padded reference, and what matches it.

	The operations that read slices of a volume keep a copy of it, prepared
	for that and about as large, in the program cache of their dispatcher.
	`context` has a dispatcher of its own, so that the copy is gone from the
	device with the reference.
	"""

	spectrum: rexlib.Array
	context: rexlib.dispatch.ExecutionContext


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
	mean of the squared amplitudes of the signal over each frequency shell
	of the padded spectrum of a map: that of the reference, or with halves
	the one their correlation gives. `data_vs_prior` tells how much the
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
	"""What is found for each particle, on the host.

	The matrix and the origin, in pixels, of its best hypothesis, the
	posterior probability of that hypothesis and the number of hypotheses
	of the coarse pass that were refined.
	"""

	matrices: np.ndarray
	origins: np.ndarray
	probabilities: np.ndarray
	significant: np.ndarray


@dataclasses.dataclass(frozen=True)
class Findings:
	"""What is found for each particle, on the device, one row for each.

	`transforms` and `shifts` are those of its best hypothesis,
	`probabilities` the posterior probability of that hypothesis and
	`significant` the number of hypotheses of the coarse pass that were
	refined. `products` holds the product of the particle and its
	projections, and `powers` the power of the projections, which the
	scale of its group comes from.
	"""

	transforms: rexlib.Array
	shifts: rexlib.Array
	probabilities: rexlib.Array
	significant: rexlib.Array
	products: rexlib.Array
	powers: rexlib.Array

	def rows(self, rows: slice) -> Findings:
		"""View the rows of some of the particles."""
		return Findings(*(
			rexlib.subarray(getattr(self, field.name), rows)
			for field in dataclasses.fields(self)
		))


@dataclasses.dataclass(frozen=True)
class Accumulators:
	"""The sums of an iteration over the particles, on the device.

	`numerator` and `denominator` are the half spectra the next map is the
	quotient of. `residual` adds up, for each frequency shell, the squared
	differences between the particles and their projections, in double
	precision.
	"""

	numerator: rexlib.Array
	denominator: rexlib.Array
	residual: rexlib.Array


@dataclasses.dataclass(frozen=True)
class Shells:
	"""What every batch takes for each frequency shell of an image.

	`weights` holds the weight of the shell in a score, `frequencies` how
	many frequencies it has, and `selected` 1 for the shells the scales are
	found over and 0 for the rest.
	"""

	weights: rexlib.Array
	frequencies: rexlib.Array
	selected: rexlib.Array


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
	scale of each group. `correlation` is that of the maps of the two halves
	in each frequency shell of an image, or None without halves.
	"""

	variance: np.ndarray
	data_vs_prior: np.ndarray
	scales: np.ndarray
	correlation: np.ndarray | None = None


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


def make_reference(
	path: Path, imaging: Imaging, big: int,
	copy: rexlib.dispatch.ExecutionContext,
) -> Reference:
	"""Read a map and make the half spectrum of its padded volume.

	`match_ctf_slices_likelihood` interpolates the spectrum with the gridding
	window, which multiplies the volume by the transform of the window. The map
	is divided by it first.
	"""
	size = imaging.size
	volume = np.asarray(vio.read(str(path), data_type=REAL))
	if volume.shape != (size,) * 3:
		message = (
			f"The reference has the shape {volume.shape}, "
			f"and the particles a box of {size} px"
		)
		raise SystemExit(message)

	padded = rexlib.zeros([big] * 3, FLOAT32)
	start = big // 2 - size // 2
	rexlib.em.correct_gridding_3d(
		to_device_array(volume, copy), imaging.window, big,
		out=rexlib.subarray(padded, (slice(start, start + size),) * 3),
	)
	service = rexlib.dispatch.get_program_service(
		rexlib.get_default_catalog()
	)
	return Reference(
		spectrum=rexlib.rfft3(padded),
		context=rexlib.get_active_execution_context().with_dispatcher(
			rexlib.dispatch.make_eager_dispatcher(service)
		),
	)


def make_search(
	arguments: argparse.Namespace, imaging: Imaging,
	copy: rexlib.dispatch.ExecutionContext,
) -> Search:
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
		matrices=to_device_array(matrices, copy),
		shifts=to_device_array(shifts, copy),
		size=coarse_size,
		transforms=to_device_array(
			(matrices * scale).astype(REAL)[:, None], copy
		),
		offsets=to_device_array(
			(shifts * scale + centre).astype(REAL), copy
		),
		pixel_size=pixel_size / scale,
		shells=rexlib.greater(
			to_device_array(select_shells(size, last), copy), zero
		),
		coarse_shells=rexlib.greater(
			to_device_array(select_shells(size, coarse_last), copy), zero
		),
		measured=to_device_array(
			(np.arange(size // 2 + 1) <= last).astype(REAL), copy
		),
		child_rotations=to_device_array(
			make_child_rotations(arguments.angular_step)[:, None], copy
		),
		child_shifts=to_device_array(
			make_child_shifts(arguments.offset_step), copy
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
	power = rexlib.em.half_spectrum_radial_power_3d(reference)
	return to_host_array(power).astype(np.float64)


def add_powers(
	batches: Iterable[Batch], power: rexlib.Array, total: rexlib.Array
) -> Iterator[Batch]:
	"""Start adding the power of each batch per shell, and its spectra."""
	for batch in batches:
		batch.spectra = rexlib.rfft2(batch.images)
		shells = rexlib.em.half_spectrum_radial_power_2d(batch.spectra)
		rexlib.add(power, rexlib.sum(shells, axes=(0,)), out=power)
		rexlib.add(total, rexlib.sum(batch.spectra, axes=(0,)), out=total)
		yield batch


def estimate_noise(
	batches: Iterable[Batch], count: int, size: int, in_flight: int,
	copy: rexlib.dispatch.ExecutionContext,
) -> np.ndarray:
	"""Estimate the variance of the noise from the particles alone.

	RELION's first estimate: the mean over the particles of the power of
	each shell, minus the power of the mean of the particles. The particles
	are taken as they are read, not centred. What they hold of the signal
	beyond their mean counts as noise.
	"""
	power = rexlib.zeros([size // 2 + 1], FLOAT32)
	total = rexlib.zeros([size, size // 2 + 1], COMPLEX64)
	complete(
		add_powers(batches, power, total), in_flight, count,
		"Estimating noise"
	)

	mean = np.abs(to_host_array(total) / count) ** 2
	of_mean = rexlib.em.half_spectrum_radial_average_2d(
		to_device_array(mean.astype(REAL), copy)
	)
	variance = (
		to_host_array(power).astype(np.float64) / count
		- to_host_array(of_mean)
	)
	return replace_negatives(variance)


def make_shells(
	model: Model, size: int, copy: rexlib.dispatch.ExecutionContext
) -> Shells:
	"""Make what every batch takes for each frequency shell.

	The weight of a shell is one over twice the variance of its noise: the
	scores add over the whole spectrum, which holds every independent
	frequency twice.
	"""
	return Shells(
		weights=to_device_array((0.5 / model.variance).astype(REAL), copy),
		frequencies=to_device_array(
			count_frequencies(size).astype(REAL), copy
		),
		selected=to_device_array(
			(model.data_vs_prior > SCALED_DATA_VS_PRIOR).astype(REAL), copy
		),
	)


def transform(batch: Batch, shells: Shells) -> None:
	"""Take the particles of a batch to Fourier space.

	A particle is moved by its origin. It is also divided by its scale,
	and its shells weigh the scale squared more: the same as multiplying
	its projections by the scale.
	"""
	scale = batch.scale
	scaled = batch.images / rexlib.reshape(scale, (len(batch), 1, 1))
	batch.spectra = rexlib.em.translate_half_spectrum_2d(
		rexlib.rfft2(scaled), batch.origins
	)
	batch.weights = shells.weights * rexlib.square(scale)


def match_coarse(
	batch: Batch, reference: Reference, run: Run
) -> rexlib.Array:
	"""Score every particle at every orientation and shift of the search.

	The result has the shape (particles, orientations, shifts). Only the
	transforms change along the orientations, so a slice of the reference
	is extracted once for all the particles and shifts.
	"""
	search, imaging = run.search, run.imaging
	cropped = rexlib.em.resize_half_spectrum_2d(batch.spectra, search.size)
	weights = rexlib.where(search.coarse_shells, batch.weights, scalar(0))
	prior = rexlib.broadcast_to(
		scalar(0),
		(len(batch), search.matrices.shape[0], search.shifts.shape[0]),
	)
	each_particle = (slice(None), None, None)
	return rexlib.em.match_ctf_slices_likelihood(
		prior,
		rexlib.subarray(cropped, each_particle),
		reference.spectrum,
		search.transforms,
		search.offsets,
		rexlib.subarray(batch.ctf, each_particle),
		rexlib.subarray(
			weights, (*each_particle, slice(0, search.size // 2 + 1))
		),
		imaging.window,
		imaging.optics,
		search.pixel_size,
		context=reference.context,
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

	orientation, shift = rexlib.divmod(position, scalar(shifts, INT64))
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
	batch: Batch, reference: Reference, children: Children, run: Run
) -> rexlib.Array:
	"""Get the posterior probability of every hypothesis of the fine pass.

	The result has the shape (particles, candidates, rotations, shifts)
	and adds up to 1 for each particle. A hypothesis whose prior is minus
	infinity is not scored and has a probability of 0.
	"""
	search, imaging = run.search, run.imaging
	each_particle = (slice(None), None, None, None)
	weights = rexlib.where(search.shells, batch.weights, scalar(0))
	scores = rexlib.em.match_ctf_slices_likelihood(
		children.prior,
		rexlib.subarray(batch.spectra, each_particle),
		reference.spectrum,
		children.transforms,
		children.shifts,
		rexlib.subarray(batch.ctf, each_particle),
		rexlib.subarray(weights, each_particle),
		imaging.window,
		imaging.optics,
		imaging.pixel_size,
		context=reference.context,
	)
	return rexlib.softmax(scores, axes=(1, 2, 3))


def pick_best(
	posterior: rexlib.Array, children: Children, found: Findings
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
	shift_count = scalar(shifts, INT64)
	rotation, shift = rexlib.divmod(position, shift_count)
	candidate = rexlib.floor_divide(rotation, scalar(rotations, INT64))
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
		rexlib.reshape(candidate * shift_count + shift, (count, 1, 1)),
		1,
		out=rexlib.subarray(found.shifts, each_particle),
	)
	rexlib.copy(children.significant, out=found.significant)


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

	They are counted on the CPU, where the arithmetic per shell is done.
	"""
	with rexlib.device("cpu"):
		counts = rexlib.em.half_spectrum_radial_count_2d(size, FLOAT64)
		return np.asarray(counts)


def correlate(
	batch: Batch,
	reference: Reference,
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
	count, shells = len(batch), imaging.size // 2 + 1
	each_particle = (slice(None), None, None, None)
	weights = search.measured * rexlib.square(batch.scale)
	zeros = rexlib.broadcast_to(scalar(0), (count, 1, 1, 1, shells))
	cross, power = rexlib.em.correlate_ctf_slices(
		zeros,
		zeros,
		rexlib.subarray(batch.spectra, each_particle),
		reference.spectrum,
		children.transforms,
		children.shifts,
		rexlib.subarray(batch.ctf, each_particle),
		posterior,
		rexlib.subarray(weights, each_particle),
		imaging.window,
		imaging.optics,
		imaging.pixel_size,
		context=reference.context,
	)
	return Correlation(
		cross=rexlib.reshape(cross, (count, shells)),
		power=rexlib.reshape(power, (count, shells)),
	)


def add_residual(
	batch: Batch, correlation: Correlation, shells: Shells,
	sums: Accumulators,
) -> None:
	"""Add up the squared differences of a batch, for each frequency shell.

	The squared difference between a particle and a projection is the
	power of the particle, minus twice their product, plus the power of
	the projection. The last two come weighted and added over the
	hypotheses of the particle, whose probabilities add up to 1. Beyond
	the last shell measured the difference is the power of the particle, as
	in RELION. The scale squared takes the three terms from the particle
	over its scale to the particle itself.
	"""
	power = rexlib.em.half_spectrum_radial_power_2d(batch.spectra)
	residual = (
		power * shells.frequencies * rexlib.square(batch.scale)
		- correlation.cross * scalar(2)
		+ correlation.power
	)
	total = rexlib.cast(rexlib.sum(residual, axes=(0,)), FLOAT64)
	rexlib.add(sums.residual, total, out=sums.residual)


def measure_scales(
	batch: Batch, correlation: Correlation, shells: Shells, found: Findings
) -> None:
	"""Find what each particle of a batch adds to the scale of its group.

	It adds over the selected shells alone. The correlation comes with the
	scale of the particle in it, once in the product and twice in the
	power, and is divided by it: the sums are of the projections as they
	are.
	"""
	selected, scale = shells.selected, batch.scale
	rexlib.sum(
		correlation.cross * selected / scale, axes=(1,), out=found.products
	)
	rexlib.sum(
		correlation.power * selected / rexlib.square(scale), axes=(1,),
		out=found.powers,
	)


def add_by_group(values: rexlib.Array, groups: Groups) -> np.ndarray:
	"""Add up a value of each particle over the particles of each group."""
	sums = np.zeros(len(groups.names))
	np.add.at(sums, groups.index, to_host_array(values))
	return sums


def estimate_scales(findings: Findings, groups: Groups) -> np.ndarray:
	"""Estimate the scale of each group of particles against the reference.

	The scale that brings the projections closest to the particles of a
	group is the sum of their products over the power of the projections.
	As RELION, a scale is kept within 5 times the median, and the scales
	are divided by their mean over the particles.
	"""
	product = add_by_group(findings.products, groups)
	power = add_by_group(findings.powers, groups)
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
	return average_denominator(sums) * spread_signal(run, big)


def average_denominator(sums: Accumulators) -> np.ndarray:
	"""Get the mean of the denominator in each shell of the padded spectrum."""
	average = rexlib.em.half_spectrum_radial_average_3d(sums.denominator)
	return to_host_array(average).astype(np.float64)


def spread_signal(run: Run, big: int) -> np.ndarray:
	"""Make the signal a voxel of the padded spectrum is expected to hold.

	As RELION, the signal of the model is multiplied by the fudge factor
	and by the padding cubed, since a voxel of the padded spectrum receives
	that much less of each particle.
	"""
	return run.model.signal * run.fudge * (big / run.imaging.size) ** 3


def nearest_shells(big: int, size: int) -> np.ndarray:
	"""Get the shell of an image nearest to each shell of a padded spectrum."""
	return np.floor(np.arange(big // 2 + 1) * size / big + 0.5)


def make_prior(run: Run, big: int) -> np.ndarray:
	"""Make what the prior of the map adds to each shell of the denominator.

	The map that is most probable under Gaussian noise and a Gaussian
	prior divides by the denominator plus one over the signal. The first
	shells get no prior, as in RELION. A shell without signal gets
	infinity, which leaves it empty.
	"""
	with np.errstate(divide="ignore"):
		prior = 1 / spread_signal(run, big)
	prior[nearest_shells(big, run.imaging.size) < FIRST_PRIOR_SHELL] = 0
	return prior.astype(REAL)


def divide(sums: Accumulators, prior: rexlib.Array) -> rexlib.Array:
	"""Divide the numerator by the denominator plus the prior, in place.

	The divisor is at least a thousandth of its mean over the shell.
	"""
	numerator, denominator = sums.numerator, sums.denominator
	big = numerator.shape[0]
	thousandth, zero, one = (scalar(value) for value in (1e-3, 0, 1))
	empty = scalar(0, COMPLEX64)
	spread = rexlib.em.radial_half_spectrum_3d(prior, big)
	weights = rexlib.add(denominator, spread, out=spread)

	# The floor is 0 where a shell holds neither data nor prior, and so is
	# the quotient.
	average = rexlib.em.half_spectrum_radial_average_3d(weights)
	floor = rexlib.em.radial_half_spectrum_3d(average * thousandth, big)
	inside = rexlib.greater(floor, zero)
	weights = rexlib.maximum(weights, floor, out=floor)
	divisor = rexlib.where(inside, weights, one)
	rexlib.divide(numerator, divisor, out=numerator)
	return rexlib.where(inside, numerator, empty, out=numerator)


def finish(
	sums: Accumulators, prior: np.ndarray, imaging: Imaging,
	copy: rexlib.dispatch.ExecutionContext,
) -> rexlib.Array:
	"""Make a map: divide, go to real space, crop, correct the window.

	The arrays of the division are gone before the transform, which needs
	the most memory of the device.
	"""
	size, window = imaging.size, imaging.window
	big = sums.numerator.shape[0]
	spectrum = divide(sums, to_device_array(prior, copy))
	volume = rexlib.irfft3(spectrum, big)
	start = big // 2 - size // 2
	box = rexlib.subarray(volume, (slice(start, start + size),) * 3)
	return rexlib.em.correct_gridding_3d(box, window, big)


def write_map(volume: rexlib.Array, output: Path) -> None:
	"""Write a map, once it is computed."""
	vio.write_single(to_host_array(volume), output)
	print(f"Map of {volume.shape[0]} px written to {output}")


def read_poses(findings: Findings, origins: np.ndarray) -> Poses:
	"""Read the poses found from the device.

	A particle is moved by its origin first, so its new origin is the old
	one minus the shift found.
	"""
	return Poses(
		matrices=to_host_array(findings.transforms)[:, :, :3],
		origins=origins - to_host_array(findings.shifts),
		probabilities=to_host_array(findings.probabilities),
		significant=to_host_array(findings.significant),
	)


# -- Halves ---------------------------------------------------------------

def set_aside(sums: Accumulators) -> Accumulators:
	"""Move the sums of a map to the host, out of the memory of the device."""
	aside = dataclasses.replace(
		sums,
		numerator=rexlib.to_host(sums.numerator),
		denominator=rexlib.to_host(sums.denominator),
	)
	rexlib.wait(aside.numerator)
	rexlib.wait(aside.denominator)
	return aside


def take_back(
	aside: Accumulators, copy: rexlib.dispatch.ExecutionContext
) -> Accumulators:
	"""Copy sums that were set aside to the device.

	The numerator, which `divide` writes over, is a copy on the CPU too.
	"""
	return dataclasses.replace(
		aside,
		numerator=rexlib.to_device_copy(aside.numerator, copy),
		denominator=rexlib.to_device(aside.denominator, copy),
	)


def join_halves(
	halves: list[Accumulators], last: int, size: int,
	copy: rexlib.dispatch.ExecutionContext,
) -> list[Accumulators]:
	"""Give both halves the mean of their sums, up to a shell of an image.

	The sums are set aside, before and after. This is what RELION does for
	its `--low_resol_join_halves`.
	"""
	big = halves[0].numerator.shape[0]
	shared = (nearest_shells(big, size) <= last).astype(REAL)
	inside = rexlib.greater(
		rexlib.em.radial_half_spectrum_3d(to_device_array(shared, copy), big),
		scalar(0),
	)

	def join(name: str) -> list[rexlib.Array]:
		first, second = (
			rexlib.to_device(getattr(sums, name), copy) for sums in halves
		)
		mean = rexlib.add(first, second)
		rexlib.multiply(mean, scalar(0.5), out=mean)
		return [
			rexlib.to_host(rexlib.where(inside, mean, own, out=own))
			for own in (first, second)
		]

	return [
		dataclasses.replace(sums, numerator=numerator, denominator=denominator)
		for sums, numerator, denominator in zip(
			halves, join("numerator"), join("denominator"), strict=True
		)
	]


def correlate_halves(
	halves: list[Accumulators], last: int, imaging: Imaging,
	copy: rexlib.dispatch.ExecutionContext,
) -> np.ndarray:
	"""Correlate the maps of the two halves in each shell of an image.

	The maps are made without a prior, and have the box of the particles.
	Beyond the last shell compared the correlation is 0.
	"""
	big = halves[0].numerator.shape[0]
	no_prior = np.zeros(big // 2 + 1, dtype=REAL)
	first, second = (
		rexlib.rfft3(finish(take_back(sums, copy), no_prior, imaging, copy))
		for sums in halves
	)
	correlation = to_host_array(
		rexlib.em.half_spectrum_radial_correlation_3d(first, second)
	).astype(np.float64)
	return np.where(np.arange(len(correlation)) <= last, correlation, 0)


def estimate_signal(
	sums: Accumulators, correlation: np.ndarray, last: int, size: int
) -> np.ndarray:
	"""Estimate the signal of the padded spectrum from the two halves.

	As RELION, maps that correlate by c hold a signal of c / (1 - c) times
	their noise. The noise of a map in the box of the particles is one over
	the mean of the denominator and the padding cubed, the part of the
	padded volume that the box is. A shell without data gets no signal, nor
	does one beyond the last shell compared.
	"""
	big = sums.denominator.shape[0]
	bounded = np.clip(
		np.interp(
			np.arange(big // 2 + 1) * size / big,
			np.arange(size // 2 + 1), correlation,
		),
		SMALLEST_CORRELATION, LARGEST_CORRELATION,
	)
	data = average_denominator(sums) * (big / size) ** 3
	known = (data > 0) & (nearest_shells(big, size) <= last)
	noise = np.divide(1, data, out=np.zeros_like(data), where=known)
	return bounded / (1 - bounded) * noise


def describe_resolution(
	correlation: np.ndarray, joined: int, last: int, imaging: Imaging
) -> str:
	"""Tell the last shell before the maps of the halves stop agreeing.

	`joined` is the last shell the halves share and `last` the last one
	compared.
	"""
	below = np.flatnonzero(correlation[1:last + 1] < RESOLVED_CORRELATION)
	resolved = below[0] if len(below) else last
	if resolved <= joined:
		return (
			f"The correlation of the halves is above {RESOLVED_CORRELATION} "
			"in no shell of their own"
		)
	resolution = imaging.size * imaging.pixel_size / resolved
	return (
		f"The correlation of the halves is above {RESOLVED_CORRELATION} up "
		f"to {resolution:.1f} A"
	)


# -- Stages ---------------------------------------------------------------

@dataclasses.dataclass(eq=False)
class Batch:
	"""Particles on the device, and what is made of them.

	`rows` tells which particles of the run they are. `spectra` are their
	half spectra. In the alignment those are centred and divided by the
	`scale` of each particle, which has the shape (particles, 1), and
	`weights` holds the weight of each frequency shell, multiplied by the
	scale squared, of shape (particles, shells).

	A batch is kept until the device is done with it. Memory given back
	earlier would be reused by the copy of a later batch, which would then
	wait for this one.
	"""

	rows: slice
	images: rexlib.Array
	origins: rexlib.Array
	ctf: rexlib.Array
	scale: rexlib.Array
	spectra: rexlib.Array | None = None
	weights: rexlib.Array | None = None

	def __len__(self) -> int:
		"""Count the particles."""
		return self.images.shape[0]

	def wait(self) -> None:
		"""Wait until the last use of the spectra of the batch."""
		rexlib.wait(self.spectra)


def read_batches(
	particles, scales: np.ndarray, imaging: Imaging, root: Path,
	arguments: argparse.Namespace, copy: rexlib.dispatch.ExecutionContext,
) -> vitrio.data.DataLoader:
	"""Read the particles in batches, ahead of their use.

	A batch holds the images, origins, CTF parameters and scales of its
	particles.
	"""
	dataset = vitrio.data.Dataset({
		"image": locate_images(particles, root, imaging.size),
		"origin": make_origins(particles, imaging.pixel_size),
		"ctf": make_ctf(particles),
		"scale": scales.astype(REAL)[:, None],
	})
	stacks = particles["rlnImageName"].str.partition("@")[2].nunique()
	return vitrio.data.DataLoader(
		dataset,
		batch_size=arguments.batch_size,
		loader=vio.loader(
			cache=stacks, executor=vio.ThreadPoolExecutor(arguments.io_threads)
		),
		prefetch=arguments.prefetch,
		allocator=make_staging_allocator(copy),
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
			rexlib.to_device(batch["scale"], copy),
		)
		start += count


def align(
	batches: Iterable[Batch],
	reference: Reference,
	shells: Shells,
	sums: Accumulators,
	findings: Findings,
	run: Run,
) -> Iterator[Batch]:
	"""Start aligning each batch and adding it to the sums."""
	for batch in batches:
		found = findings.rows(batch.rows)
		transform(batch, shells)
		scores = match_coarse(batch, reference, run)
		children = refine_candidates(scores, run.search)
		posterior = match_fine(batch, reference, children, run)
		pick_best(posterior, children, found)
		insert(batch, children, posterior, sums, run)
		correlation = correlate(batch, reference, children, run, posterior)
		measure_scales(batch, correlation, shells, found)
		add_residual(batch, correlation, shells, sums)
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


def make_sums(big: int, size: int) -> Accumulators:
	"""Make the sums of an iteration on the device, all of them 0."""
	shape = [big, big, big // 2 + 1]
	return Accumulators(
		numerator=rexlib.zeros(shape, COMPLEX64),
		denominator=rexlib.zeros(shape, FLOAT32),
		residual=rexlib.zeros([size // 2 + 1], FLOAT64),
	)


def make_findings(count: int) -> Findings:
	"""Make the rows of the particles on the device, not yet written."""
	return Findings(
		transforms=rexlib.empty([count, 3, 4], FLOAT32),
		shifts=rexlib.empty([count, 2], FLOAT32),
		probabilities=rexlib.empty([count], FLOAT32),
		significant=rexlib.empty([count], INT64),
		products=rexlib.empty([count], FLOAT32),
		powers=rexlib.empty([count], FLOAT32),
	)


def summarize(
	sums: Accumulators, findings: Findings, run: Run
) -> Spectra:
	"""Turn the sums of an iteration into its spectra and scales.

	The variance of the noise in a shell is the mean of the squared
	differences over the particles and the frequencies of the shell.
	"""
	count = run.groups.sizes.sum()
	frequencies = count_frequencies(run.imaging.size)
	return Spectra(
		variance=replace_negatives(
			to_host_array(sums.residual) / (count * frequencies)
		),
		data_vs_prior=weigh_data_against_prior(sums, run),
		scales=estimate_scales(findings, run.groups),
	)


def make_model(
	particles, reference: Reference, groups: Groups, imaging: Imaging,
	files: Files, arguments: argparse.Namespace,
	copy: rexlib.dispatch.ExecutionContext,
) -> Model:
	"""Read the previous model, or estimate one from the particles."""
	signal = measure_signal(reference.spectrum)
	if files.previous_model is not None:
		model = read_model(files.previous_model, signal, imaging, groups)
		print(f"Noise spectrum and scales of {files.previous_model}")
		return model

	first = particles.iloc[:NOISE_PARTICLES]
	count, size = len(first), imaging.size
	batches = read_batches(
		first, np.ones(count), imaging, files.root, arguments, copy
	)
	variance = estimate_noise(
		upload(batches, size, copy), count, size, arguments.in_flight, copy
	)
	print(f"Noise spectrum estimated from {count} particles")
	return Model(
		variance=variance,
		signal=signal,
		data_vs_prior=predict_data_vs_prior(
			variance, signal, size, len(particles) * arguments.tau2_fudge
		),
		scales=np.ones(len(groups.names)),
	)


def iterate(
	particles, imaging: Imaging, files: Files,
	arguments: argparse.Namespace, copy: rexlib.dispatch.ExecutionContext,
) -> tuple[Run, Accumulators, Findings]:
	"""Find the pose of every particle and add it to the sums of the next map.

	The reference is gone when it returns, so the memory of the device is
	free for the next map.
	"""
	size, count = imaging.size, len(particles)
	big = round(arguments.pad * size / 2) * 2
	search = make_search(arguments, imaging, copy)
	print(
		f"{count} particles of {size} px at {imaging.pixel_size} A, "
		f"compared at {search.size} px with "
		f"{search.matrices.shape[0]} orientations and "
		f"{search.shifts.shape[0]} shifts"
	)

	groups = find_groups(particles)
	reference = make_reference(files.reference, imaging, big, copy)
	model = make_model(
		particles, reference, groups, imaging, files, arguments, copy
	)
	run = Run(imaging, search, model, groups, arguments.tau2_fudge)

	sums, findings = make_sums(big, size), make_findings(count)
	batches = read_batches(
		particles, model.scales[groups.index], imaging, files.root, arguments,
		copy
	)
	aligned = align(
		upload(batches, size, copy), reference,
		make_shells(model, size, copy), sums, findings, run
	)
	complete(aligned, arguments.in_flight, count, "Aligning")
	return run, sums, findings


def refine(
	particles, optics, imaging: Imaging, files: Files,
	arguments: argparse.Namespace, copy: rexlib.dispatch.ExecutionContext,
) -> None:
	"""Run an iteration of all the particles against one reference."""
	run, sums, findings = iterate(particles, imaging, files, arguments, copy)
	pixel_size = imaging.pixel_size
	poses = read_poses(findings, make_origins(particles, pixel_size))
	write_particles(
		set_poses(particles, poses, pixel_size), optics, arguments.output
	)
	write_model(run, summarize(sums, findings, run), files.model)
	prior = make_prior(run, sums.numerator.shape[0])
	write_map(finish(sums, prior, imaging, copy), files.volume)


def refine_halves(
	particles, optics, imaging: Imaging, files: Files,
	arguments: argparse.Namespace, copy: rexlib.dispatch.ExecutionContext,
) -> None:
	"""Run an iteration of each half of the particles, and compare the two.

	The halves run one after the other. The sums of a half wait on the host,
	so the device holds one reference and the sums of one map at a time.
	"""
	size, pixel_size = imaging.size, imaging.pixel_size
	aligned, runs, halves, findings = [], [], [], []
	for half in HALVES:
		members = particles[particles["rlnRandomSubset"] == half]
		own = files.of_half(half)
		print(f"Half {half}, against {own.reference}")
		run, sums, found = iterate(members, imaging, own, arguments, copy)
		poses = read_poses(found, make_origins(members, pixel_size))
		aligned.append(set_poses(members, poses, pixel_size))
		runs.append(run)
		halves.append(set_aside(sums))
		findings.append(found)
		del sums
	write_particles(
		pd.concat(aligned).sort_index(), optics, arguments.output
	)

	last = last_shell(size, pixel_size, arguments.max_resolution)
	joined = 0
	if arguments.join_resolution is not None:
		joined = last_shell(size, pixel_size, arguments.join_resolution)
		halves = join_halves(halves, joined, size, copy)
	correlation = correlate_halves(halves, last, imaging, copy)
	print(describe_resolution(correlation, joined, last, imaging))

	for half, before, aside, found in zip(
		HALVES, runs, halves, findings, strict=True
	):
		own, sums = files.of_half(half), take_back(aside, copy)
		run = dataclasses.replace(before, model=dataclasses.replace(
			before.model, signal=estimate_signal(sums, correlation, last, size)
		))
		spectra = dataclasses.replace(
			summarize(sums, found, run), correlation=correlation
		)
		write_model(run, spectra, own.model)
		prior = make_prior(run, sums.numerator.shape[0])
		write_map(finish(sums, prior, imaging, copy), own.volume)


def main() -> None:
	"""Run the iteration the command line names."""
	arguments = parse_arguments()
	particles, optics = read_particles(
		arguments.star, arguments.subset, arguments.halves, arguments.limit
	)
	imaging = make_imaging(particles, optics, arguments.window)
	files = Files(
		root=arguments.star.parent if arguments.root is None
		else arguments.root,
		reference=arguments.reference,
		previous_model=arguments.previous_model,
		volume=arguments.volume,
		model=arguments.model,
	)

	begin = time.perf_counter()
	with open_device(arguments) as compute:
		copy = make_copy_context(compute)
		refinement = refine_halves if arguments.halves else refine
		refinement(particles, optics, imaging, files, arguments, copy)
	print(f"Finished in {time.perf_counter() - begin:.1f} s")


if __name__ == "__main__":
	main()
