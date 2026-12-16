# Reconstruct

Reconstructs a volume from the particles of a RELION STAR file, with
their orientations, origins and CTF parameters, by direct Fourier
inversion:

1. vitrio reads the particle images, transforms and CTF parameters in
   batches, ahead of their use, into memory of the device's host affinity.
2. Each batch is copied to the device on a queue of its own, while the
   device computes the batch before it. `rexlib.rfft2` takes it to Fourier
   space, and `rexlib.em.insert_ctf_slices` adds it to a numerator and a
   denominator, in place.
3. The denominator is floored at a thousandth of the average of its shell
   (`rexlib.em.half_spectrum_radial_average_3d` and
   `rexlib.em.radial_half_spectrum_3d`) and divides the numerator. Beyond
   the last shell the quotient is 0, as in RELION.
4. `rexlib.irfft3` takes the quotient back to real space. The box of the
   particles is cropped out of the padded volume and corrected for the
   gridding window with `rexlib.em.correct_gridding_3d`.

## Data

A RELION STAR file with a `particles` and an `optics` table. The
particles need `rlnImageName`, `rlnAngleRot`, `rlnAngleTilt`,
`rlnAnglePsi`, `rlnOriginXAngst` and `rlnOriginYAngst` (or `rlnOriginX`
and `rlnOriginY`), `rlnDefocusU`, `rlnDefocusV`, `rlnDefocusAngle` and,
optionally, `rlnPhaseShift` and `rlnRandomSubset`. The optics group of the
first particle gives the pixel size, the box size, the voltage, the
spherical aberration and the amplitude contrast for all of them.

The image names are relative to the directory of the STAR file, or to
`--root`.

## Running

```
python reconstruct.py particles.star volume.mrc
```

| Option | Default | Meaning |
|---|---|---|
| `-d`, `--device` | `cpu` | Device computing, as `cpu` or `cuda:0` |
| `-b`, `--batch-size` | 256 | Particles inserted per call |
| `--pad` | 2 | Padding of the volume over the box of the particles |
| `--window` | `linear` | Gridding window: `nearest`, `linear` or `kaiser-bessel` |
| `--max-resolution` | Nyquist | Highest resolution inserted, in angstroms |
| `--subset` | all | Only the particles of this `rlnRandomSubset`, 1 or 2 |
| `--limit` | all | Only the first particles |
| `--no-ctf` | off | Insert without the CTF |
| `--root` | the STAR file's directory | Directory the image names are relative to |
| `--prefetch` | 4 | Batches read ahead |
| `--in-flight` | 3 | Batches enqueued ahead of the one the device is done with |
| `-j`, `--threads` | one per hardware thread, or `REXLIB_NUM_THREADS` | Threads computing, for the `cpu` device |
| `--io-threads` | 8 | Threads reading the particles |

The volume is written as an MRC file of the box size of the particles.

## Devices

The same program runs on any device. Everything the loop touches is made on
the device before it starts, nothing is read back until the volume is done,
and the loop only enqueues: a batch's copy, transform and insertion return
before they have run on a device that runs commands later. The host
therefore waits for the batch `--in-flight` places behind the one it has
just enqueued (`rexlib.wait`), so that the memory it holds for batches the
device has not reached stays bounded.

The batches are read into arrays that rexlib allocated in the memory of the
device's host affinity, through vitrio's `allocator`. On a CUDA device that
memory is page locked, and the copy to the device is asynchronous. On the
CPU it is the memory the computation uses, and the copy is an alias.

The script prints the time spent waiting for reads, enqueuing and waiting
for the device. A run bound by the device spends its time in the last, and
one bound by reading in the first; the time of each step on the device is
for a profiler.
