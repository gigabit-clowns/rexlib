#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only

"""Reconstruct a volume from the particles of a RELION STAR file.

Direct Fourier reconstruction with rexlib, on any device:

1. The particles, with their transforms and CTF parameters, form a
	`vitrio.data.Dataset`, gone through in batches by a `DataLoader` that
	reads the next batches on its thread pool while the current one is
	used. The batches are read into memory of the device's host affinity,
	the memory it copies from fastest.
2. Each batch is copied to the device on a queue of its own, so that the
	copy of one batch overlaps the computation of the one before.
3. Each batch is taken to Fourier space with `rexlib.rfft2`.
4. `rexlib.em.insert_ctf_slices` (or `insert_slices` with `--no-ctf`) adds
	the batch to a numerator and a denominator, in place.
5. The numerator is divided by the denominator, floored at a thousandth of
	the average of its shell and 0 beyond the last shell as RELION does,
	taken back to real space with
	`rexlib.irfft3`, cropped to the box of the particles and corrected for
	the gridding window with `rexlib.em.correct_gridding_3d`.

Nothing is read back from the device until the volume is done. The loop
only enqueues work, and waits for the batch `--in-flight` places behind the
one it enqueues, so that the host never runs further ahead than that.

	python reconstruct.py particles.star volume.mrc

The STAR file holds an optics and a particles table. Image names are
relative to `--root`, the directory of the STAR file unless given.
"""

from __future__ import annotations

import argparse
import math
import time
from collections import deque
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


def make_batches(
	particles, pixel_size: float, root: Path, arguments: argparse.Namespace,
	staging: StagingAllocator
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
		allocator=staging,
	)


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


class StagingAllocator:
	"""Make the arrays vitrio reads into out of memory of the host affinity.

	On a device with memory of its own that memory is page locked, which the
	device copies from asynchronously and at the speed of the bus. On the CPU
	it is the memory the computation uses, and the copy is an alias.

	vitrio hands the arrays out as NumPy arrays over that memory, and a copy
	to the device needs the `rexlib.Array` they view: `take` gives them back.
	"""

	def __init__(self, context: rexlib.dispatch.ExecutionContext) -> None:
		"""Allocate in the host memory of a context."""
		self._context = context
		self._arrays: dict[int, rexlib.Array] = {}

	def __call__(self, shape: tuple[int, ...], dtype: np.dtype) -> np.ndarray:
		"""Allocate an array of a shape and a type."""
		array = rexlib.empty(
			list(shape), NUMERICAL_TYPES[np.dtype(dtype)],
			affinity=HOST, context=self._context,
		)
		view = np.asarray(array)
		self._arrays[view.ctypes.data] = array
		return view

	def take(self, batch: dict[str, np.ndarray]) -> dict[str, rexlib.Array]:
		"""Take the arrays that the NumPy arrays of a batch view.

		The allocator keeps nothing of the batch afterwards.
		"""
		return {
			name: self._arrays.pop(view.ctypes.data)
			for name, view in batch.items()
		}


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

	volume = rexlib.irfft3(numerator, big)
	start = big // 2 - size // 2
	box = rexlib.subarray(volume, (slice(start, start + size),) * 3)
	return rexlib.em.correct_gridding_3d(box, window, big)


class Inserter:
	"""Insert batches of particles into a numerator and a denominator.

	What every batch uses is made once, on the device, and the accumulators
	live there until the volume is done.
	"""

	def __init__(
		self,
		arguments: argparse.Namespace,
		group,
		staging: StagingAllocator,
		copy: rexlib.dispatch.ExecutionContext,
	) -> None:
		"""Make the accumulators of a run and what its batches share."""
		self.size = int(group["rlnImageSize"])
		self.big = round(arguments.pad * self.size / 2) * 2
		self.pixel_size = float(group["rlnImagePixelSize"])
		self.no_ctf = arguments.no_ctf
		self.window = make_window(arguments.window)
		self.optics = rexlib.em.CtfOptics(
			float(group["rlnVoltage"]),
			float(group["rlnSphericalAberration"]),
			float(group["rlnAmplitudeContrast"]),
		)
		self.staging = staging
		self.copy = copy

		self.radial = to_device_array(
			radial_weights(
				self.size, self.pixel_size, arguments.max_resolution
			),
			copy,
		)
		self.no_shifts = rexlib.zeros([2], FLOAT32)
		self.unit_weight = rexlib.ones([], FLOAT32)
		shape = [self.big, self.big, self.big // 2 + 1]
		self.numerator = rexlib.zeros(shape, COMPLEX64)
		self.denominator = rexlib.zeros(shape, FLOAT32)

	def insert(self, batch: dict[str, np.ndarray]) -> rexlib.Array:
		"""Enqueue the insertion of a batch and return its spectra.

		The spectra are the last array the batch's commands use, so waiting
		for them is waiting for the batch.
		"""
		arrays = self.staging.take(batch)
		images, transforms, ctf = (
			rexlib.to_device(arrays[name], self.copy)
			for name in ("image", "transform", "ctf")
		)
		slices = rexlib.rfft2(images)
		if self.no_ctf:
			rexlib.em.insert_slices(
				self.numerator, self.denominator,
				slices, transforms, self.radial,
				self.window,
				shifts=self.no_shifts, weights=self.unit_weight,
				numerator_out=self.numerator,
				denominator_out=self.denominator,
			)
		else:
			rexlib.em.insert_ctf_slices(
				self.numerator, self.denominator,
				slices, transforms, ctf,
				self.radial, self.window, self.optics, self.pixel_size,
				shifts=self.no_shifts, weights=self.unit_weight,
				numerator_out=self.numerator,
				denominator_out=self.denominator,
			)
		return slices

	def finish(self) -> np.ndarray:
		"""Make the volume of the box of the particles, on the host."""
		volume = finish(
			self.numerator, self.denominator, self.size, self.window
		)
		return np.asarray(rexlib.to_host(volume))


def insert_batches(
	batches: vitrio.data.DataLoader,
	inserter: Inserter,
	arguments: argparse.Namespace,
	total: int,
) -> None:
	"""Insert every batch, keeping the host a few batches ahead of the device."""
	timings = {"read": 0.0, "enqueue": 0.0, "device": 0.0}
	in_flight: deque[tuple[rexlib.Array, int]] = deque()
	progress = tqdm(
		total=total, unit="particle", unit_scale=True,
		desc="Inserting", smoothing=0.1,
	)
	started = time.perf_counter()

	def wait_for_oldest() -> None:
		slices, count = in_flight.popleft()
		begin = time.perf_counter()
		rexlib.wait(slices)
		timings["device"] += time.perf_counter() - begin
		progress.update(count)

	with progress:
		iterator = iter(batches)
		while True:
			begin = time.perf_counter()
			batch = next(iterator, None)
			timings["read"] += time.perf_counter() - begin
			if batch is None:
				break

			begin = time.perf_counter()
			count = len(batch["image"])
			in_flight.append((inserter.insert(batch), count))
			timings["enqueue"] += time.perf_counter() - begin

			if len(in_flight) > arguments.in_flight:
				wait_for_oldest()
		while in_flight:
			wait_for_oldest()

	print(
		f"{total} particles in {time.perf_counter() - started:.1f} s: "
		f"waiting for reads {timings['read']:.1f} s, "
		f"enqueuing {timings['enqueue']:.1f} s, "
		f"waiting for the device {timings['device']:.1f} s"
	)


def main() -> None:
	"""Reconstruct the particles the command line names."""
	arguments = parse_arguments()
	particles, optics = read_particles(
		arguments.star, arguments.subset, arguments.limit
	)
	group = optics.loc[particles["rlnOpticsGroup"].iloc[0]]
	pixel_size = float(group["rlnImagePixelSize"])
	size = int(group["rlnImageSize"])
	print(
		f"{len(particles)} particles of {size} px at {pixel_size} A, "
		f"into a volume of {round(arguments.pad * size / 2) * 2} px"
	)

	root = arguments.root
	if root is None:
		root = arguments.star.parent

	with open_device(arguments) as compute:
		copy = make_copy_context(compute)
		staging = StagingAllocator(copy)
		batches = make_batches(particles, pixel_size, root, arguments, staging)
		inserter = Inserter(arguments, group, staging, copy)
		insert_batches(batches, inserter, arguments, len(particles))

		begin = time.perf_counter()
		volume = inserter.finish()
	vio.write_single(volume, arguments.output)
	print(
		f"Volume of {size} px written to {arguments.output} "
		f"in {time.perf_counter() - begin:.1f} s"
	)


if __name__ == "__main__":
	main()
