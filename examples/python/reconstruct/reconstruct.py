#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only

"""Reconstruct a volume from the particles of a RELION STAR file.

Direct Fourier reconstruction with rexlib, on any device. The particles
stream through three stages, each batch of them under way while the batches
before it are in the next stages:

1. `read_batches`: vitrio reads the images, the transforms and the CTF
	parameters on its thread pool, into memory of the device's host
	affinity, the memory it copies from fastest.
2. `upload`: a batch is copied to the device, on a queue of its own.
3. `insert`: `rexlib.rfft2` takes the batch to Fourier space, and
	`rexlib.em.insert_ctf_slices` (or `insert_slices` with `--no-ctf`) adds
	it to a numerator and a denominator, in place.

The last two only enqueue work. `run` draws batches through the stages and
waits for the one `--in-flight` places behind the newest, which is all that
holds the host back. Nothing is read back from the device until the volume
is done.

`finish` then divides the numerator by the denominator, floored at a
thousandth of the average of its shell and 0 beyond the last shell as
RELION does. The quotient is taken back to real space with
`rexlib.irfft3`, cropped to the box of the particles and corrected for the
gridding window with `rexlib.em.correct_gridding_3d`.

	python reconstruct.py particles.star volume.mrc

The STAR file holds an optics and a particles table. Image names are
relative to `--root`, the directory of the STAR file unless given.
"""

from __future__ import annotations

import argparse
import math
import time
from collections import deque
from collections.abc import Iterable, Iterator
from dataclasses import dataclass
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
		"-d", "--device", default="cpu",
		help="device computing, as 'cpu' or 'cuda:0' (default: %(default)s)"
	)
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
		"--in-flight", type=int, default=3,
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


# -- Device ---------------------------------------------------------------

HOST = rexlib.hardware.MemoryResourceAffinity.host
FLOAT32 = rexlib.NumericalType.float32
COMPLEX64 = rexlib.NumericalType.complex_float32
NUMERICAL_TYPES = {
	np.dtype(np.float32): FLOAT32,
	np.dtype(np.int64): rexlib.NumericalType.int64,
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


# -- Stages ---------------------------------------------------------------

@dataclass(eq=False)
class Batch:
	"""Particles on the device, and the spectra made of them.

	A batch is kept until the device is done with it. Memory given back
	earlier would be reused by the copy of a later batch, which would then
	wait for this one.
	"""

	images: rexlib.Array
	transforms: rexlib.Array
	ctf: rexlib.Array
	spectra: rexlib.Array | None = None

	def __len__(self) -> int:
		"""Count the particles."""
		return self.images.shape[0]

	def wait(self) -> None:
		"""Wait until the batch is inserted, the last use of its spectra."""
		rexlib.wait(self.spectra)


@dataclass(eq=False)
class Accumulators:
	"""The sums the slices are inserted into, half spectra of a volume."""

	numerator: rexlib.Array
	denominator: rexlib.Array


def read_batches(
	particles, pixel_size: float, size: int, root: Path,
	arguments: argparse.Namespace, copy: rexlib.dispatch.ExecutionContext,
) -> vitrio.data.DataLoader:
	"""Read the images, transforms and CTFs in batches, ahead of their use."""
	dataset = vitrio.data.Dataset({
		"image": locate_images(particles, root, size),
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
		allocator=make_staging_allocator(copy),
	)


def upload(
	batches: Iterable[dict[str, rexlib.Array]],
	size: int,
	copy: rexlib.dispatch.ExecutionContext,
) -> Iterator[Batch]:
	"""Start copying each batch to the device."""
	for batch in batches:
		count = len(batch["image"])
		images = rexlib.reshape(batch["image"], [count, size, size])
		yield Batch(
			rexlib.to_device(images, copy),
			rexlib.to_device(batch["transform"], copy),
			rexlib.to_device(batch["ctf"], copy),
		)


def insert(
	batches: Iterable[Batch],
	accumulators: Accumulators,
	radial: rexlib.Array,
	window: rexlib.em.GriddingWindow,
	optics: rexlib.em.CtfOptics | None,
	pixel_size: float,
) -> Iterator[Batch]:
	"""Start inserting each batch, weighted by its CTF if given the optics."""
	numerator, denominator = accumulators.numerator, accumulators.denominator
	common = {
		"shifts": rexlib.zeros([2], FLOAT32),
		"weights": rexlib.ones([], FLOAT32),
		"numerator_out": numerator,
		"denominator_out": denominator,
	}
	for batch in batches:
		batch.spectra = rexlib.rfft2(batch.images)
		if optics is None:
			rexlib.em.insert_slices(
				numerator, denominator, batch.spectra, batch.transforms,
				radial, window, **common
			)
		else:
			rexlib.em.insert_ctf_slices(
				numerator, denominator, batch.spectra, batch.transforms,
				batch.ctf, radial, window, optics, pixel_size, **common
			)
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


def run(batches: Iterable[Batch], in_flight: int, total: int) -> None:
	"""Draw every batch through the stages, and wait for each in turn.

	No batch is left when it returns, so the memory of the device is free
	for what follows.
	"""
	with tqdm(total=total, unit="particle", desc="Inserting") as progress:
		for batch in keep_in_flight(batches, in_flight):
			batch.wait()
			progress.update(len(batch))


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


def make_accumulators(big: int) -> Accumulators:
	"""Make the accumulators of a volume on the device, at zero."""
	shape = [big, big, big // 2 + 1]
	return Accumulators(
		rexlib.zeros(shape, COMPLEX64), rexlib.zeros(shape, FLOAT32)
	)


def divide(accumulators: Accumulators) -> rexlib.Array:
	"""Divide the numerator by the floored denominator, in place."""
	numerator, denominator = accumulators.numerator, accumulators.denominator
	big = numerator.shape[0]
	thousandth, zero, one = (
		rexlib.full([1], value, FLOAT32) for value in (1e-3, 0, 1)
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
	return numerator


def finish(
	accumulators: Accumulators, size: int, window: rexlib.em.GriddingWindow
) -> rexlib.Array:
	"""Make the volume: divide, go to real space, crop, correct the window.

	The arrays of the division are gone before the transform, which needs
	the most memory of the device.
	"""
	spectrum = divide(accumulators)
	big = spectrum.shape[0]
	volume = rexlib.irfft3(spectrum, big)
	start = big // 2 - size // 2
	box = rexlib.subarray(volume, (slice(start, start + size),) * 3)
	return rexlib.em.correct_gridding_3d(box, window, big)


def main() -> None:
	"""Reconstruct the particles the command line names."""
	arguments = parse_arguments()
	particles, groups = read_particles(
		arguments.star, arguments.subset, arguments.limit
	)
	group = groups.loc[particles["rlnOpticsGroup"].iloc[0]]
	pixel_size = float(group["rlnImagePixelSize"])
	size = int(group["rlnImageSize"])
	big = round(arguments.pad * size / 2) * 2
	root = arguments.star.parent if arguments.root is None else arguments.root
	window = make_window(arguments.window)
	optics = None if arguments.no_ctf else rexlib.em.CtfOptics(
		float(group["rlnVoltage"]),
		float(group["rlnSphericalAberration"]),
		float(group["rlnAmplitudeContrast"]),
	)
	print(
		f"{len(particles)} particles of {size} px at {pixel_size} A, "
		f"into a volume of {big} px"
	)

	begin = time.perf_counter()
	with open_device(arguments) as compute:
		copy = make_copy_context(compute)
		accumulators = make_accumulators(big)
		radial = to_device_array(
			radial_weights(size, pixel_size, arguments.max_resolution), copy
		)
		batches = read_batches(
			particles, pixel_size, size, root, arguments, copy
		)
		uploaded = upload(batches, size, copy)
		inserted = insert(
			uploaded, accumulators, radial, window, optics, pixel_size
		)
		run(inserted, arguments.in_flight, len(particles))

		volume = rexlib.to_host(finish(accumulators, size, window))
		vio.write_single(np.asarray(volume), arguments.output)
	print(
		f"Volume of {size} px written to {arguments.output} "
		f"in {time.perf_counter() - begin:.1f} s"
	)


if __name__ == "__main__":
	main()
