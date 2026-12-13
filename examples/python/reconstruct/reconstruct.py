#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only

"""Reconstruct a volume from the particles of a RELION STAR file.

Direct Fourier reconstruction with rexlib:

1. The particles, with their transforms and CTF parameters, form a
	`vitrio.data.Dataset`, gone through in batches by a `DataLoader` that
	reads the next batches on its thread pool while the current one is
	used.
2. Each batch is taken to Fourier space with `rexlib.rfft2`.
3. `rexlib.em.insert_ctf_slices` (or `insert_slices` with `--no-ctf`) adds
	the batch to a numerator and a denominator, in place.
4. The numerator is divided by the denominator, floored at a thousandth of
	the average of its shell and 0 beyond the last shell as RELION does,
	taken back to real space with
	`rexlib.irfft3`, cropped to the box of the particles and corrected for
	the gridding window with `rexlib.em.correct_gridding_3d`.

	python reconstruct.py particles.star volume.mrc

The STAR file holds an optics and a particles table. Image names are
relative to `--root`, the directory of the STAR file unless given.
"""

from __future__ import annotations

import argparse
import math
import time
from pathlib import Path

import numpy as np
import rexlib
import starfile
import vitrio as vio
import vitrio.data
from tqdm import tqdm


def parse_arguments() -> argparse.Namespace:
	"""Parse the command line."""
	parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
	parser.add_argument(
		"star", type=Path, help="RELION STAR file of the particles"
	)
	parser.add_argument("output", type=Path, help="MRC file of the volume")
	parser.add_argument(
		"-b", "--batch-size", type=int, default=256,
		help="particles inserted per call (default: %(default)s)"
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
		"--max-resolution", type=float, default=None,
		help="highest resolution inserted, in angstroms "
		"(default: Nyquist)"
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
		"--no-ctf", action="store_true",
		help="insert without the CTF"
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


def make_transforms(particles, pixel_size: np.ndarray) -> np.ndarray:
	"""Make the 3x4 transforms [A | t] of rexlib, t the particle's offset.

	RELION shifts an image by its origin to centre the particle, so the
	centre of the volume projects onto minus the origin.
	"""
	matrices = euler_matrices(
		particles["rlnAngleRot"], particles["rlnAngleTilt"],
		particles["rlnAnglePsi"]
	)
	if "rlnOriginXAngst" in particles:
		shift_x = particles["rlnOriginXAngst"].to_numpy() / pixel_size
		shift_y = particles["rlnOriginYAngst"].to_numpy() / pixel_size
	else:
		shift_x = particles["rlnOriginX"].to_numpy()
		shift_y = particles["rlnOriginY"].to_numpy()
	transforms = np.zeros((len(particles), 3, 4), dtype=np.float32)
	transforms[:, :, :3] = matrices
	transforms[:, 0, 3] = -shift_x
	transforms[:, 1, 3] = -shift_y
	return transforms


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
	], axis=-1).astype(np.float32)


def make_batches(
	particles, pixel_size: float, root: Path, arguments: argparse.Namespace
) -> vitrio.data.DataLoader:
	"""Make the loader of the batches of images, transforms and CTFs."""
	dataset = vitrio.data.Dataset({
		"image": vitrio.data.ImageSource(
			vitrio.data.parse_locations(particles["rlnImageName"], root=root),
			data_type=np.float32,
		),
		"transform": make_transforms(particles, pixel_size),
		"ctf": make_ctf(particles),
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


# -- Reconstruction -------------------------------------------------------

def make_window(name: str) -> rexlib.em.GriddingWindow:
	"""Make the gridding window that a name of the command line names."""
	if name == "nearest":
		return rexlib.em.GriddingWindow.nearest()
	if name == "linear":
		return rexlib.em.GriddingWindow.linear()
	return rexlib.em.GriddingWindow.kaiser_bessel(half_width=2.0, shape=9.0)


def radial_weights(size: int, pixel_size: float, max_resolution: float | None):
	"""Make unit weights up to the shell of a resolution, 0 beyond it."""
	shells = size // 2 + 1
	weights = np.ones(shells, dtype=np.float32)
	if max_resolution is not None:
		last = math.floor(size * pixel_size / max_resolution)
		weights[last + 1:] = 0
	return weights


def finish(
	numerator: rexlib.Array,
	denominator: rexlib.Array,
	size: int,
	window: rexlib.em.GriddingWindow,
) -> rexlib.Array:
	"""Divide, go back to real space, crop and correct for the window."""
	big = numerator.shape[0]
	thousandth, zero, one = (
		rexlib.from_dlpack(np.array([value], dtype=np.float32))
		for value in (1e-3, 0, 1)
	)

	# The floor is 0 beyond the last shell and where nothing was inserted,
	# and so is the quotient.
	average = rexlib.em.half_spectrum_radial_average_3d(denominator)
	floor = rexlib.em.radial_half_spectrum_3d(average * thousandth, big)
	inside = rexlib.greater(floor, zero)
	weights = rexlib.maximum(denominator, floor, out=floor)
	divisor = rexlib.where(inside, weights, one)
	for part in (rexlib.real(numerator), rexlib.imag(numerator)):
		rexlib.divide(part, divisor, out=part)
		rexlib.where(inside, part, zero, out=part)

	volume = rexlib.irfft3(numerator, big)
	start = big // 2 - size // 2
	box = rexlib.subarray(volume, (slice(start, start + size),) * 3)
	return rexlib.em.correct_gridding_3d(box, window, big)


def main() -> None:
	"""Reconstruct the particles the command line names."""
	arguments = parse_arguments()
	particles, optics = read_particles(
		arguments.star, arguments.subset, arguments.limit
	)
	group = optics.loc[particles["rlnOpticsGroup"].iloc[0]]
	pixel_size = float(group["rlnImagePixelSize"])
	size = int(group["rlnImageSize"])
	big = round(arguments.pad * size / 2) * 2
	print(
		f"{len(particles)} particles of {size} px at {pixel_size} A, "
		f"into a volume of {big} px"
	)

	root = arguments.root
	if root is None:
		root = arguments.star.parent
	optics_of_group = rexlib.em.CtfOptics(
		float(group["rlnVoltage"]),
		float(group["rlnSphericalAberration"]),
		float(group["rlnAmplitudeContrast"]),
	)
	window = make_window(arguments.window)
	radial = rexlib.from_dlpack(
		radial_weights(size, pixel_size, arguments.max_resolution)
	)

	batches = make_batches(particles, pixel_size, root, arguments)
	cpu = rexlib.cpu.create_cpu_device_session(arguments.threads)

	shape = (big, big, big // 2 + 1)
	numerator = rexlib.from_dlpack(np.zeros(shape, dtype=np.complex64))
	denominator = rexlib.from_dlpack(np.zeros(shape, dtype=np.float32))

	timings = {"wait": 0.0, "fft": 0.0, "insert": 0.0}
	done = 0
	started = time.perf_counter()
	progress = tqdm(
		total=len(particles), unit="particle", unit_scale=True,
		desc="Inserting", smoothing=0.1,
	)
	with progress, rexlib.device(cpu):
		iterator = iter(batches)
		while True:
			begin = time.perf_counter()
			batch = next(iterator, None)
			timings["wait"] += time.perf_counter() - begin
			if batch is None:
				break

			begin = time.perf_counter()
			slices = rexlib.rfft2(rexlib.from_dlpack(batch["image"]))
			timings["fft"] += time.perf_counter() - begin

			begin = time.perf_counter()
			transforms = rexlib.from_dlpack(batch["transform"])
			if arguments.no_ctf:
				rexlib.em.insert_slices(
					numerator, denominator,
					slices, transforms, radial,
					window,
					numerator_out=numerator, denominator_out=denominator,
				)
			else:
				rexlib.em.insert_ctf_slices(
					numerator, denominator,
					slices, transforms,
					rexlib.from_dlpack(batch["ctf"]),
					radial, window, optics_of_group, pixel_size,
					numerator_out=numerator, denominator_out=denominator,
				)
			timings["insert"] += time.perf_counter() - begin

			done += len(batch["image"])
			progress.update(len(batch["image"]))

	total = time.perf_counter() - started
	print(
		f"{done} particles in {total:.1f} s: "
		f"waiting for reads {timings['wait']:.1f} s, "
		f"FFT {timings['fft']:.1f} s, insertion {timings['insert']:.1f} s"
	)

	begin = time.perf_counter()
	with rexlib.device(cpu):
		volume = np.asarray(finish(numerator, denominator, size, window))
	vio.write_single(volume, arguments.output)
	print(
		f"Volume of {size} px written to {arguments.output} "
		f"in {time.perf_counter() - begin:.1f} s"
	)


if __name__ == "__main__":
	main()
