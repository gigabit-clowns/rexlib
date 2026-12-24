# Expectation maximization

Runs one expectation-maximization iteration of a 3D refinement on the
particles of a RELION STAR file: from a reference map to the pose of every
particle and to the next map. The expectation step is a global search in
a coarse and a fine pass that ignores the orientations the file holds.

1. The reference map is divided by the transform of the gridding window
   (`rexlib.em.correct_gridding_3d`), padded and taken to Fourier space
   with `rexlib.rfft3`.
2. vitrio reads the particle images in batches, ahead of their use, into
   memory of the device's host affinity, and each batch is copied to the
   device on a queue of its own.
   `rexlib.rfft2` takes each batch to Fourier space and
   `rexlib.em.translate_half_spectrum_2d` moves every particle by the
   origin the file gives it, so the shifts searched are the same for all
   of them.
3. Without a previous model the noise spectrum is estimated once, from
   the first 1000 particles, as RELION does before its first iteration:
   the mean power of the particles in each frequency shell
   (`rexlib.em.half_spectrum_radial_average_2d`) minus the power of their
   mean. The weight of a shell is one over twice its noise. A particle
   is divided by the scale of its group and its shells weigh the scale
   squared more, which is the same as multiplying its projections by the
   scale.
4. The coarse pass: `rexlib.em.resize_half_spectrum_2d` crops the spectra
   to the resolution of the pass, and `rexlib.em.match_ctf_slices_likelihood`
   scores every particle at every orientation and shift.
5. The candidates: `rexlib.top_k` takes the best hypotheses of each
   particle, `rexlib.logsumexp` and `rexlib.exp` turn their scores into
   posterior probabilities, and `rexlib.cumulative_sum` tells which of
   them are needed to hold `--mass` of it. `rexlib.take_along_axis`
   gathers their orientations and shifts.
6. The fine pass: every candidate is refined into 8 orientations
   (`rexlib.matmul`) and 4 shifts, a quarter of a step to each side.
   `rexlib.em.match_ctf_slices_likelihood` scores them at the full size, with a
   prior of minus infinity for the candidates that are not needed, which are
   then not scored. `rexlib.softmax` gives the posterior probability of every
   hypothesis.
7. The maximization step: `rexlib.em.insert_ctf_slices` adds every
   particle to a numerator and a denominator at each hypothesis of its
   fine pass, with the transforms and shifts the matching took and the
   posterior probabilities as weights. A hypothesis whose probability
   is 0 adds nothing.
8. The next map is the numerator over the denominator plus a prior, as
   RELION regularizes it: one over the power of the reference in each
   frequency shell (`rexlib.em.half_spectrum_radial_average_3d`), times
   `--tau2-fudge` and the padding cubed. The first 5 shells get no prior.
   A shell where the data weigh much less than the prior stays near 0.
   The quotient is taken back to real space, cropped and corrected for
   the window, as in [reconstruct](../reconstruct/).
9. The noise spectrum of the next iteration:
   `rexlib.em.correlate_ctf_slices` correlates every particle with its
   projections at the hypotheses of its fine pass, shell by shell and
   weighted by the posterior probabilities. With the power of the
   particle they give the squared difference between the two, and its
   mean over the particles is the noise spectrum. Beyond the last shell
   compared it is the power of the particles.
10. The scale of each group of particles is the sum of the correlations
    of its particles over the sum of the power of their projections, as
    in RELION: over the shells where the particles are expected to weigh
    more than 3 times the prior, kept within 5 times the median and
    divided by the mean scale of the particles. The particles of a
    micrograph are a group. The scales found are those of the particles
    against the reference, whatever scales the run applied.

The orientations are a Fibonacci lattice of viewing directions times the
in-plane angles, both at `--angular-step`. The scores and the
probabilities stay in rexlib arrays from the matching of the coarse pass
to the insertion.

## Data

A RELION STAR file with a `particles` and an `optics` table, and the
reference map as an MRC file with the box and the pixel size of the
particles. The particles need `rlnImageName`, `rlnDefocusU`,
`rlnDefocusV`, `rlnDefocusAngle` and, optionally, `rlnOriginXAngst` and
`rlnOriginYAngst` (or `rlnOriginX` and `rlnOriginY`), `rlnPhaseShift`,
`rlnRandomSubset` and `rlnGroupName` or `rlnMicrographName`, which names
the group of a particle. Without either all the particles are one group.
The optics group of the first particle gives the pixel
size, the box size, the voltage, the spherical aberration and the
amplitude contrast for all of them.

The image names are relative to the directory of the STAR file, or to
`--root`.

The images have to be of the box size of the optics group. A stack that
declares them as volumes of one section is read as one of images.

The reference has to be on the scale of the particles, as a map
reconstructed from them is, for example by
[reconstruct](../reconstruct/). Without a previous model the noise
spectrum comes from the power of the particles themselves, and what they
hold of the signal beyond their mean counts as noise. That suits
particles with noise, and is no estimate at all for images without it.

## Running

```
python expectation_maximization.py particles.star reference.mrc \
    aligned.star volume.mrc model.star [-p previous_model.star]
```

| Option | Default | Meaning |
|---|---|---|
| `-d`, `--device` | `cpu` | Device computing, as `cpu` or `cuda:0` |
| `-b`, `--batch-size` | 32 | Particles aligned per call |
| `-a`, `--angular-step` | 15 | Step between orientations, in degrees |
| `-s`, `--offset-step` | 2 | Step between shifts, in pixels |
| `-r`, `--offset-range` | 6 | Largest shift from the origin of a particle, in pixels |
| `-k`, `--candidates` | 64 | Hypotheses of the coarse pass refined for each particle, at most |
| `-m`, `--mass` | 0.999 | Posterior probability the refined hypotheses of a particle hold |
| `-p`, `--previous-model` | none | Model of a previous run, whose noise spectrum and scales this one starts from |
| `-t`, `--tau2-fudge` | 4 | Factor on the power of the reference in the prior of the next map, RELION's T |
| `--max-resolution` | Nyquist | Highest resolution compared, in angstroms |
| `--coarse-resolution` | twice `--max-resolution` | Highest resolution of the coarse pass, in angstroms |
| `--pad` | 2 | Padding of the volume over the box of the particles |
| `--window` | `linear` | Gridding window: `nearest`, `linear` or `kaiser-bessel` |
| `--subset` | all | Only the particles of this `rlnRandomSubset`, 1 or 2 |
| `--limit` | all | Only the first particles |
| `--root` | the STAR file's directory | Directory the image names are relative to |
| `--prefetch` | 4 | Batches read ahead |
| `--in-flight` | 1 | Batches enqueued ahead of the one the device is done with |
| `-j`, `--threads` | one per hardware thread, or `REXLIB_NUM_THREADS` | Threads computing, for the `cpu` device |
| `--io-threads` | 8 | Threads reading the particles |

The first output is the STAR file of the input with `rlnAngleRot`,
`rlnAngleTilt` and `rlnAnglePsi` of the most probable hypothesis of each
particle, its origin moved by the shift of that hypothesis, its posterior
probability as `rlnMaxValueProbDistribution` and the number of candidates
refined as `rlnNrOfSignificantSamples`. The second is the next map, an
MRC file with the box of the particles. It adds every particle at all the
hypotheses of its fine pass, so it is not the map
[reconstruct](../reconstruct/) makes from the first output.

The third output is a STAR file with some of the tables of a RELION
`_model.star` file, in RELION's units:

| Table | Columns |
|---|---|
| `model_general` | `rlnOriginalImageSize`, `rlnPixelSize`, `rlnPaddingFactor`, `rlnNrGroups`, `rlnTau2FudgeFactor` |
| `model_class_1` | For each frequency shell, `rlnReferenceTau2`, half the power of the reference, and `rlnSsnrMap`, how much the particles weigh against the prior in the next map |
| `model_groups` | For each group, `rlnGroupName`, `rlnGroupNrParticles` and `rlnGroupScaleCorrection`, its scale |
| `model_optics_group_1` | For each frequency shell, `rlnSigma2Noise`, the noise spectrum found from the differences between the particles and their projections |

The noise spectrum holds whatever the projections do not explain: the
noise, and the signal that the steps of the search miss. With little
noise the second is most of it at low resolution.

## More than one iteration

The program runs one iteration. The next one is another run, on the
outputs of the first:

```
python expectation_maximization.py aligned.star volume.mrc \
    aligned_2.star volume_2.mrc model_2.star -p model.star
```

A previous model gives the run:

- its noise spectrum, in place of the estimate from the first particles;
- the scale of each group it names. A group it does not name has a scale
  of 1;
- how much the particles weighed against the prior in each shell, which
  selects the shells the new scales are found over.

Its image size and pixel size have to be those of the particles. The
power of the reference is not read from it: it is measured on the
reference of the run.

The orientations of the input are still ignored, so every run is a
global search. Other things RELION does are left out: the particles are
not masked, their norm is not corrected, the mean of an image (shell 0)
is neither compared nor inserted, all the particles share one noise
spectrum, as one optics group, and the power of the reference does not
come from the Fourier shell correlation of two half-maps.

## Devices

The same program runs on any device. The batches stream through three
stages, each a generator that starts the work of a batch and hands it on
without waiting for it:

| Stage | Where it runs |
|---|---|
| `read_batches` | The threads of vitrio, `--prefetch` batches ahead |
| `upload` | The copy queue of the device |
| `align` | The compute queue of the device |

The loop in `complete` holds the only wait: for the batch `--in-flight`
places behind the newest one. A batch keeps its memory on the device until
then. One batch in flight is enough to keep a CUDA device busy: a batch
takes hundreds of kernels, and the driver holds the host back once about a
thousand of them wait on a queue, so more of them only take memory.

Nothing is read back while the batches run. The sums stay on the device,
and so does what is found for each particle, in a row of its own: its
pose, its probability and what it adds to the scale of its group, 76
bytes. They are read once, after the last batch, and the values of the
particles of a group are added up on the host.

What bounds the box size is the memory of the device. It holds four half
spectra of the padded volume while the batches run: the reference, the
copy of it the device prepares to read slices from, and the two sums, one
of which is real. That is 28 bytes per voxel of a half spectrum, 2.7 GB for
288 px at a padding of 2. `--pad` lowers it. The reference and its copy are
gone before the next map is made.

The table of scores of a batch holds one float32 per particle,
orientation and shift, which is what bounds the batch size.
