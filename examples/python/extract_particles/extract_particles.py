#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only

r"""Extract normalized particles from micrographs into MRC stacks.

Reads the STAR files RELION 3.1 and later write: one with the micrographs,
and one that leads to the coordinates picked on each. A box is cropped
around each coordinate, normalized and stored in a stack, and a STAR file
describing the particles is written, which RELION reads.

	extract_particles.py -m micrographs.star \
		-c AutoPick/job006/autopick.star -o particles.star -b 256

The particles stream through three stages, each batch of them under way
while the batches before it are in the next stages:

1. vitrio crops the boxes of a batch out of its micrograph, on its thread
	pool, into a rexlib array filled with NaN. A box that reaches past the
	edge of the micrograph is read only as far as the micrograph goes, and
	the rest of it stays NaN.
2. `rexlib.em.standardize_background_2d` normalizes the batch. The mean of
	the background of a box, the pixels farther than `--background-radius`
	from its centre, is subtracted, and its standard deviation divides.
	Pixels that are NaN, or beyond `--white-dust` or `--black-dust`
	standard deviations, become standard normal noise. The noise of a
	particle is keyed by its row in the output, so it does not depend on
	the batches. Unlike RELION, no ramp is subtracted.
3. vitrio writes the batch to its stack, on the same thread pool.

The pixels stay in arrays rexlib allocates, which vitrio reads into and
writes from. The program always computes on the CPU, and takes no device:
reading and writing bound it, not the computation.

The coordinates are listed as RELION 4 and later list them, in a STAR file
that pairs each micrograph with its coordinate file, or as RELION 3.1 does,
by a file named `coords_suffix<suffix>`: the coordinates of the micrograph
`<Job>/jobNNN/<name>.mrc` are then in `<name><suffix>`, in the directory of
that file.

The particles go to a single stack named after the output,
`particles.mrcs` here, unless `--stack-file` names another or `--stack-dir`
asks for a stack per micrograph. They are stored as float32, or as float16
with `--data-type`.

A coordinate is truncated to a whole pixel and lands at `box_size // 2`
within its box, which is where RELION puts it.

Paths are used as the STAR files spell them, so a relative one is relative
to the working directory, the RELION project.
"""

from __future__ import annotations

import argparse
import math
import os
import re
from collections import Counter, deque
from collections.abc import Iterable, Iterator, Sequence
from dataclasses import dataclass
from pathlib import Path, PurePosixPath
from typing import TypeVar

import numpy as np
import pandas as pd
import rexlib
import starfile
import vitrio as vio
from tqdm import tqdm

MICROGRAPH_NAME = "rlnMicrographName"
COORDINATE_FILE = "rlnMicrographCoordinates"
PICK_TYPE = "rlnMicrographPickType"
# Slowest axis first, which is the order vitrio indexes an image in.
CENTRE = ["rlnCoordinateY", "rlnCoordinateX"]
IMAGE_NAME = "rlnImageName"
MICROGRAPH_PIXEL_SIZE = "rlnMicrographPixelSize"
IMAGE_PIXEL_SIZE = "rlnImagePixelSize"
IMAGE_SIZE = "rlnImageSize"
IMAGE_DIMENSIONALITY = "rlnImageDimensionality"

COORDS_SUFFIX = "coords_suffix"
JOB_DIRECTORY = re.compile(r"/job\d{3}[^/]*/")
STACK_SUFFIX = ".mrcs"
PATCH_DATA_TYPE = rexlib.NumericalType.float32
STACK_DATA_TYPES = ("float32", "float16")

# How many particles of a micrograph are read in one call, and how many such
# calls are under way at once. Their product bounds the memory the particles
# in flight take.
BATCH_SIZE = 128
BATCHES_IN_FLIGHT = 8
# How many complete stacks are finished at once. Finishing one waits for it
# to reach the storage, while the next ones are written.
STACKS_FINISHING = 16

T = TypeVar("T")


@dataclass(frozen=True, eq=False)
class Batch:
	"""Particles of one micrograph, read in one call and written in one."""

	micrograph: vio.ImageLocation
	centres: np.ndarray
	noise_keys: rexlib.Array
	destinations: list[vio.ImageLocation]


def positive_int(text: str) -> int:
	"""Parse a whole number greater than 0."""
	value = int(text)
	if value < 1:
		raise argparse.ArgumentTypeError(f"{value} is not positive")
	return value


def positive_float(text: str) -> float:
	"""Parse a number greater than 0."""
	value = float(text)
	if not value > 0:
		raise argparse.ArgumentTypeError(f"{value} is not positive")
	return value


def parse_arguments(argv: Sequence[str] | None = None) -> argparse.Namespace:
	"""Parse the command line."""
	parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
	parser.add_argument(
		"-m", "--micrographs", type=Path, required=True,
		help="STAR file with the micrographs, as RELION writes it"
	)
	parser.add_argument(
		"-c", "--coordinates", type=Path, required=True,
		help="STAR file pairing each micrograph with its coordinate file, "
		f"or RELION 3.1's {COORDS_SUFFIX}<suffix> file"
	)
	parser.add_argument(
		"-o", "--output", type=Path, required=True,
		help="STAR file to write the particles to"
	)
	parser.add_argument(
		"-b", "--box-size", type=positive_int, required=True,
		help="side of the box cropped around each coordinate, in pixels"
	)
	parser.add_argument(
		"-r", "--background-radius", type=positive_float,
		help="radius of the circle the background lies outside of, in "
		"pixels (default: 3/8 of the box size, as in RELION)"
	)
	parser.add_argument(
		"--white-dust", type=positive_float, default=math.inf,
		help="standard deviations above the mean beyond which a pixel is "
		"replaced with noise (default: none)"
	)
	parser.add_argument(
		"--black-dust", type=positive_float, default=math.inf,
		help="standard deviations below the mean beyond which a pixel is "
		"replaced with noise (default: none)"
	)
	stacks = parser.add_mutually_exclusive_group()
	stacks.add_argument(
		"--stack-file", type=Path,
		help="write every particle to this stack (default: the output "
		f"with the suffix {STACK_SUFFIX})"
	)
	stacks.add_argument(
		"--stack-dir", type=Path,
		help="write a stack for each micrograph under this directory "
		"instead"
	)
	parser.add_argument(
		"--data-type", choices=STACK_DATA_TYPES, default="float32",
		help="data type of the stacks (default: %(default)s)"
	)
	parser.add_argument(
		"-j", "--threads", type=positive_int, default=None,
		help="threads computing (default: one per hardware thread, or "
		"REXLIB_NUM_THREADS)"
	)
	parser.add_argument(
		"--io-threads", type=positive_int, default=os.cpu_count() or 1,
		help="threads reading and writing (default: %(default)s)"
	)
	return parser.parse_args(argv)


# -- STAR files -----------------------------------------------------------

def read_micrographs(path: Path) -> tuple[pd.DataFrame, pd.DataFrame]:
	"""Read the micrographs and their optics groups."""
	blocks = starfile.read(path, always_dict=True)
	if "micrographs" not in blocks or "optics" not in blocks:
		raise SystemExit(
			f"{path} is not a micrographs STAR file of RELION 3.1 or later"
		)
	return blocks["micrographs"], blocks["optics"]


def list_coordinate_files(path: Path) -> pd.DataFrame:
	"""Read the coordinate file of each micrograph, as RELION 4 lists it."""
	blocks = starfile.read(path, always_dict=True)
	if "coordinate_files" not in blocks:
		raise SystemExit(f"{path} does not list coordinate files")
	pick_type = blocks.get("general", {}).get(PICK_TYPE, "particles")
	if pick_type != "particles":
		raise SystemExit(f"{path} holds {pick_type}, not particles")
	return blocks["coordinate_files"]


def derive_coordinate_files(
	path: Path,
	micrographs: pd.Series
) -> pd.DataFrame:
	"""Name the coordinate file of each micrograph, as RELION 3.1 does.

	A micrograph whose coordinate file does not exist is left out.
	"""
	suffix = path.name.replace(COORDS_SUFFIX, "", 1)
	files = [
		path.parent / (strip_job_directory(name) + suffix)
		for name in micrographs
	]
	paired = pd.DataFrame({
		MICROGRAPH_NAME: micrographs,
		COORDINATE_FILE: [str(file) for file in files],
	})
	return paired[[file.exists() for file in files]]


def strip_job_directory(micrograph: str) -> str:
	"""Drop the directory of the job that wrote a file, and its extension."""
	match = JOB_DIRECTORY.search(micrograph)
	inside = micrograph[match.end():] if match else micrograph
	return str(PurePosixPath(inside).with_suffix(""))


def read_particles(
	coordinate_files: pd.DataFrame,
	micrographs: pd.DataFrame
) -> pd.DataFrame:
	"""List the particles, each with what is known of its micrograph."""
	if coordinate_files.empty:
		raise SystemExit("no micrograph has a coordinate file")
	known = set(micrographs[MICROGRAPH_NAME])
	unknown = set(coordinate_files[MICROGRAPH_NAME]) - known
	if unknown:
		raise SystemExit(
			f"{len(unknown)} micrographs with coordinates are not among the "
			f"micrographs, such as {min(unknown)}"
		)

	picked = [
		starfile.read(file).assign(**{MICROGRAPH_NAME: micrograph})
		for micrograph, file in zip(
			coordinate_files[MICROGRAPH_NAME],
			coordinate_files[COORDINATE_FILE],
			strict=True
		)
	]
	particles = pd.concat(picked, ignore_index=True)
	if particles.empty:
		raise SystemExit("there are no coordinates to extract")

	inherited = [
		column for column in micrographs.columns
		if column == MICROGRAPH_NAME or column not in particles.columns
	]
	return particles.merge(
		micrographs[inherited], on=MICROGRAPH_NAME, validate="many_to_one"
	)


def describe_images(
	optics: pd.DataFrame,
	box_size: int
) -> pd.DataFrame:
	"""Add to the optics groups what RELION asks of extracted particles."""
	return optics.assign(**{
		IMAGE_PIXEL_SIZE: optics[MICROGRAPH_PIXEL_SIZE],
		IMAGE_SIZE: box_size,
		IMAGE_DIMENSIONALITY: 2,
	})


# -- Stacks ---------------------------------------------------------------

def name_stacks(
	micrographs: pd.Series,
	stack_file: Path,
	stack_dir: Path | None
) -> pd.Series:
	"""Name the stack each particle goes to."""
	if stack_dir is None:
		return pd.Series(str(stack_file), index=micrographs.index)
	return micrographs.map(
		lambda name: str(stack_dir / Path(name).with_suffix(STACK_SUFFIX).name)
	)


def assign_destinations(stacks: pd.Series) -> list[vio.ImageLocation]:
	"""Give each particle the next free image of its stack."""
	indices = stacks.groupby(stacks).cumcount()
	return [
		vio.ImageLocation(*place)
		for place in zip(stacks, indices, strict=True)
	]


class OutputStacks:
	"""The stacks being written, each finished as soon as it is complete.

	Finishing a stack flushes it, which waits for the storage. So a stack
	whose last particle is stored starts finishing at once, while the next
	ones are written, and a few finish at the same time: before another
	starts, the oldest of them is waited for.
	"""

	def __init__(
		self,
		writers: vio.FileImageWriterProvider,
		destinations: Iterable[vio.ImageLocation],
		box_size: int,
		data_type: vio.NumericalType
	) -> None:
		"""Declare every stack at its final size."""
		self._writers = writers
		self._awaited = Counter(place.key for place in destinations)
		self._finishing: deque[vio.Completion] = deque()
		for path, size in self._awaited.items():
			Path(path).parent.mkdir(parents=True, exist_ok=True)
			writers.declare(
				path,
				vio.ImageDescriptor(
					(size, box_size, box_size), 2, data_type
				)
			)

	def mark_stored(
		self,
		destinations: Iterable[vio.ImageLocation]
	) -> None:
		"""Finish the stacks these particles were the last ones of."""
		arrived = Counter(place.key for place in destinations)
		self._awaited.subtract(arrived)
		for path in arrived:
			if not self._awaited[path]:
				if len(self._finishing) == STACKS_FINISHING:
					self._finishing.popleft().get()
				self._finishing.append(self._writers.close_async(path))

	def finish(self) -> None:
		"""Wait for every stack still finishing."""
		while self._finishing:
			self._finishing.popleft().get()


# -- Extraction -----------------------------------------------------------

def locate_micrograph(path: str) -> vio.ImageLocation:
	"""Address the one image a micrograph file holds."""
	match vio.query_descriptor(path).extents:
		case (_, _):
			return vio.ImageLocation(path)
		case (1, _, _):
			return vio.ImageLocation(path, 0)
		case extents:
			raise SystemExit(f"{path} is not a single image: it is {extents}")


def make_batches(
	particles: pd.DataFrame,
	destinations: Sequence[vio.ImageLocation]
) -> Iterator[Batch]:
	"""Split the particles of each micrograph into batches."""
	centres = particles[CENTRE].to_numpy().astype(np.int64)
	by_micrograph = particles.groupby(MICROGRAPH_NAME, sort=False).indices
	for name, rows in by_micrograph.items():
		micrograph = locate_micrograph(name)
		for start in range(0, len(rows), BATCH_SIZE):
			chunk = rows[start:start + BATCH_SIZE]
			yield Batch(
				micrograph,
				centres[chunk],
				rexlib.from_dlpack(chunk.astype(np.uint64)),
				[destinations[row] for row in chunk]
			)


def keep_in_flight(items: Iterable[T]) -> Iterator[T]:
	"""Yield the items in order, with some of them already drawn.

	Drawing an item is what starts its work. So when one is handed over to
	be waited for, the next `BATCHES_IN_FLIGHT` are under way.
	"""
	window: deque[T] = deque()
	for item in items:
		window.append(item)
		if len(window) == BATCHES_IN_FLIGHT:
			yield window.popleft()
	yield from window


def allocate_patches(count: int, box_size: int) -> rexlib.Array:
	"""Allocate the patches of a batch, with every pixel NaN."""
	return rexlib.full(
		(count, box_size, box_size), math.nan, PATCH_DATA_TYPE,
		affinity=rexlib.hardware.MemoryResourceAffinity.host
	)


def start_reads(
	batches: Iterable[Batch],
	loader: vio.ImageLoader,
	box_size: int
) -> Iterator[tuple[Batch, rexlib.Array, vio.Completion]]:
	"""Start cropping the particles of each batch into an array of its own."""
	for batch in batches:
		patches = allocate_patches(len(batch.destinations), box_size)
		reading = vio.read_patches_async(
			loader, patches, batch.micrograph, batch.centres
		)
		yield batch, patches, reading


def standardize(
	reads: Iterable[tuple[Batch, rexlib.Array, vio.Completion]],
	background_radius: float,
	bounds: tuple[float, float]
) -> Iterator[tuple[Batch, rexlib.Array]]:
	"""Normalize each batch once it has been read."""
	for batch, patches, reading in reads:
		reading.get()
		standardized = rexlib.em.standardize_background_2d(
			patches, batch.noise_keys, background_radius, bounds
		)
		yield batch, standardized


def start_writes(
	batches: Iterable[tuple[Batch, rexlib.Array]],
	saver: vio.ImageSaver
) -> Iterator[tuple[Batch, vio.Completion]]:
	"""Start storing each batch."""
	for batch, patches in batches:
		yield batch, vio.write_batch_async(
			saver, patches, batch.destinations
		)


def extract(
	particles: pd.DataFrame,
	destinations: Sequence[vio.ImageLocation],
	arguments: argparse.Namespace
) -> None:
	"""Crop every particle out of its micrograph, normalize and store it."""
	box_size = arguments.box_size
	background_radius = arguments.background_radius or 3 * box_size / 8
	bounds = (-arguments.black_dust, arguments.white_dust)

	executor = vio.ThreadPoolExecutor(arguments.io_threads)
	loader = vio.loader(cache=BATCHES_IN_FLIGHT, executor=executor)
	writers = vio.writer_provider()
	saver = vio.saver(writers, executor=executor)
	data_type = vio.NumericalType(np.dtype(arguments.data_type))
	stacks = OutputStacks(writers, destinations, box_size, data_type)

	batches = make_batches(particles, destinations)
	reads = start_reads(batches, loader, box_size)
	normalized = standardize(
		keep_in_flight(reads), background_radius, bounds
	)
	writes = start_writes(normalized, saver)
	progress = tqdm(total=len(particles), unit="particle")
	# Always the CPU: reading and writing bound the extraction.
	cpu = rexlib.cpu.create_cpu_device_session(arguments.threads)
	with progress, rexlib.device(cpu):
		for batch, writing in keep_in_flight(writes):
			writing.get()
			stacks.mark_stored(batch.destinations)
			progress.update(len(batch.destinations))

	stacks.finish()


def main(argv: Sequence[str] | None = None) -> None:
	"""Extract the particles the command line names."""
	arguments = parse_arguments(argv)

	micrographs, optics = read_micrographs(arguments.micrographs)
	if COORDS_SUFFIX in arguments.coordinates.name:
		coordinate_files = derive_coordinate_files(
			arguments.coordinates, micrographs[MICROGRAPH_NAME]
		)
	else:
		coordinate_files = list_coordinate_files(arguments.coordinates)
	particles = read_particles(coordinate_files, micrographs)

	stacks = name_stacks(
		particles[MICROGRAPH_NAME],
		arguments.stack_file or arguments.output.with_suffix(STACK_SUFFIX),
		arguments.stack_dir
	)
	destinations = assign_destinations(stacks)

	extract(particles, destinations, arguments)

	particles.insert(0, IMAGE_NAME, [str(place) for place in destinations])
	starfile.write(
		{
			"optics": describe_images(optics, arguments.box_size),
			"particles": particles,
		},
		arguments.output
	)


if __name__ == "__main__":
	main()
