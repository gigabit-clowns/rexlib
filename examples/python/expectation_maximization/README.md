# Expectation maximization

Aligns the particles of a RELION STAR file against a reference map: the
coarse pass of the expectation step of a 3D refinement, as a global search
that ignores the orientations the file holds.

1. The reference map is divided by the transform of the gridding window
   (`rexlib.em.correct_gridding_3d`), padded and taken to Fourier space
   with `rexlib.rfft3`.
2. vitrio reads the particle images in batches, ahead of their use.
   `rexlib.rfft2` takes each batch to Fourier space and
   `rexlib.em.translate_half_spectrum_2d` moves every particle by the
   origin the file gives it, so the shifts searched are the same for all
   of them.
3. The weight of each frequency shell is one over twice the mean power of
   the batch in that shell (`rexlib.em.half_spectrum_radial_average_2d`).
4. `rexlib.em.resize_half_spectrum_2d` crops the spectra to the resolution
   of the pass, and `rexlib.em.match_ctf_slices` scores every particle at
   every orientation and shift.
5. `rexlib.top_k` picks the best hypothesis of each particle, and
   `rexlib.take_along_axis` its orientation and its shift.

The orientations are a Fibonacci lattice of viewing directions times the
in-plane angles, both at `--angular-step`. The scores stay in rexlib
arrays from the matching to the choice of the best one.

## Data

A RELION STAR file with a `particles` and an `optics` table, and the
reference map as an MRC file with the box and the pixel size of the
particles. The particles need `rlnImageName`, `rlnDefocusU`,
`rlnDefocusV`, `rlnDefocusAngle` and, optionally, `rlnOriginXAngst` and
`rlnOriginYAngst` (or `rlnOriginX` and `rlnOriginY`), `rlnPhaseShift` and
`rlnRandomSubset`. The optics group of the first particle gives the pixel
size, the box size, the voltage, the spherical aberration and the
amplitude contrast for all of them.

The image names are relative to the directory of the STAR file, or to
`--root`.

The reference has to be on the scale of the particles, as a map
reconstructed from them is, for example by
[reconstruct](../reconstruct/). The weights of the shells come from the
power of the particles themselves, signal included. That suits particles
with noise, and is no estimate at all for images without it.

## Running

```
python expectation_maximization.py particles.star reference.mrc aligned.star
```

| Option | Default | Meaning |
|---|---|---|
| `-b`, `--batch-size` | 32 | Particles aligned per call |
| `-a`, `--angular-step` | 15 | Step between orientations, in degrees |
| `-s`, `--offset-step` | 2 | Step between shifts, in pixels |
| `-r`, `--offset-range` | 6 | Largest shift from the origin of a particle, in pixels |
| `--max-resolution` | Nyquist | Highest resolution compared, in angstroms |
| `--coarse-resolution` | twice `--max-resolution` | Highest resolution of the coarse pass, in angstroms |
| `--pad` | 2 | Padding of the volume over the box of the particles |
| `--window` | `linear` | Gridding window: `nearest`, `linear` or `kaiser-bessel` |
| `--subset` | all | Only the particles of this `rlnRandomSubset`, 1 or 2 |
| `--limit` | all | Only the first particles |
| `--root` | the STAR file's directory | Directory the image names are relative to |
| `--prefetch` | 4 | Batches read ahead |
| `--threads` | 8 | Threads reading the particles |

The output is the STAR file of the input with `rlnAngleRot`,
`rlnAngleTilt` and `rlnAnglePsi` of the best orientation of each particle
and its origin moved by the best shift. The table of scores of a batch
holds one float32 per particle, orientation and shift, which is what
bounds the batch size.
