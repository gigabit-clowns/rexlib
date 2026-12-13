# Reconstruct

Reconstructs a volume from the particles of a RELION STAR file, with
their orientations, origins and CTF parameters, by direct Fourier
inversion:

1. vitrio reads the particle images in batches, ahead of their use.
2. `rexlib.rfft2` takes each batch to Fourier space, and
   `rexlib.em.insert_ctf_slices` adds it to a numerator and a denominator,
   in place.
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
| `-b`, `--batch-size` | 256 | Particles inserted per call |
| `--pad` | 2 | Padding of the volume over the box of the particles |
| `--window` | `linear` | Gridding window: `nearest`, `linear` or `kaiser-bessel` |
| `--max-resolution` | Nyquist | Highest resolution inserted, in angstroms |
| `--subset` | all | Only the particles of this `rlnRandomSubset`, 1 or 2 |
| `--limit` | all | Only the first particles |
| `--no-ctf` | off | Insert without the CTF |
| `--root` | the STAR file's directory | Directory the image names are relative to |
| `--prefetch` | 4 | Batches read ahead |
| `-j`, `--threads` | one per hardware thread, or `REXLIB_NUM_THREADS` | Threads computing |
| `--io-threads` | 8 | Threads reading the particles |

The volume is written as an MRC file of the box size of the particles. The
script prints the time spent waiting for reads, in the FFT and in the
insertion.
