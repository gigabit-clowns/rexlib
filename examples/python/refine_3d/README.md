# 3D refinement

Refines a map against the particles of a RELION STAR file, as RELION's
`relion_refine --auto_refine --split_random_halves` does: from a first
reference at low resolution to two independent half-maps, the pose of every
particle and the map of all of them. It follows what RELION does, not its
arithmetic, with the operations of rexlib alone.

The particles are split in two halves. An iteration aligns each half to its
own map and makes the next maps; what the two agree on gives the resolution
of the next iteration and the prior of the maps. The search of the poses
gets finer whenever the resolution and the poses stop changing, and the run
ends once the search is finer than what the data tell apart.

## An iteration

Before the particles, on the host:

1. The sizes. The particles are compared some shells beyond the resolution
   (`fine`), and the coarse pass at what its angular step tells apart across
   the particle (`coarse`). The particles are cropped to those sizes in
   Fourier space, and the references and the sums of the next maps hold
   the frequencies of `fine` only, padded by `--pad`. An iteration at low
   resolution costs what its resolution needs, not what the box does.
2. The accuracy of the poses, from 100 particles: how far a projection of
   the reference has to turn, and to move, to lower the likelihood a
   hundred times (`rexlib.em.extract_slices`, `rexlib.em.ctf_2d` and
   `rexlib.em.match_ctf_slices`).
3. The search. A global one is a HEALPix grid of viewing directions times
   the in-plane angles, the same for every particle. From
   `--local-healpix-order` on it is a grid of rotations around the pose a
   particle has, with a Gaussian prior, 3 standard deviations wide. The
   grids are turned by a random fraction of their step in every iteration.

For every batch of particles of a half, on the device:

4. The particles are masked, brought to the mean norm and divided by the
   scale of their group, taken to Fourier space (`rexlib.rfft2`), cropped
   (`rexlib.em.resize_half_spectrum_2d`) and moved by their origins
   (`rexlib.em.translate_half_spectrum_2d`).
5. The coarse pass: `rexlib.em.match_ctf_slices` scores every particle at
   every orientation and shift, on top of the prior of the shifts and, in a
   local search, of the orientations. A local search makes the transforms
   of each particle with `rexlib.matmul`.
6. The candidates: `rexlib.top_k`, `rexlib.logsumexp` and
   `rexlib.cumulative_sum` keep the hypotheses that hold `--mass` of the
   posterior probability of a particle, and `rexlib.take_along_axis`
   gathers their orientations, shifts and priors.
7. The fine pass: every candidate is refined into 8 orientations and 4
   shifts, a quarter of a step to each side, scored at the size of the
   iteration. `rexlib.softmax` gives their posterior probabilities.
8. `rexlib.em.insert_ctf_slices` adds the particle to the sums of its half
   at every hypothesis, weighted by its probability.
   `rexlib.em.correlate_ctf_slices` compares it with its projections shell
   by shell, which gives the noise spectrum, the scale of each group and
   the norm of each particle.

After the two halves:

9. The sums of the two halves are averaged below `--low-resol-join-halves`,
   or below the resolution while it is lower, so the half-maps keep one
   orientation.
10. The Fourier shell correlation of the two numerators
    (`rexlib.em.half_spectrum_radial_average_3d`) gives how much the data
    weigh against the prior in each shell, `FSC / (1 - FSC)` times
    `--tau2-fudge`, and the resolution: the last shell before they weigh
    less.
11. Each half-map is its numerator over its denominator plus the prior,
    floored at a thousandth of the mean of the shell, taken to real space
    (`rexlib.irfft3`), cropped, corrected for the gridding window
    (`rexlib.em.correct_gridding_3d`) and masked.
12. The host reads what was found for each particle, and updates the noise
    spectrum and the scales of each half, the norms, the width of the prior
    of the shifts and the counters that decide the next search.

The first iteration starts from the reference filtered to `--ini-high` and
from the noise spectrum of the first 1000 particles. With `--firstiter-cc`
it gives all the probability of a particle to the hypothesis of the best
normalized cross-correlation, for a reference that is not on the scale of
the particles, and the maps it makes are filtered to `--ini-high` again.

The last iteration compares all the frequencies of the particles. It writes
each half-map without prior, and one map of the sums of both halves, whose
prior is that of a map of twice the particles.

## Data

A RELION STAR file with a `particles` and an `optics` table, and the
reference map as an MRC file with the box and the pixel size of the
particles. The particles need `rlnImageName`, `rlnDefocusU`,
`rlnDefocusV` and `rlnDefocusAngle`, and, optionally:

- `rlnOriginXAngst` and `rlnOriginYAngst` (or `rlnOriginX` and
  `rlnOriginY`), the origins the run starts from;
- `rlnAngleRot`, `rlnAngleTilt` and `rlnAnglePsi`, which only a run that
  starts with a local search reads;
- `rlnRandomSubset`, the half of each particle. Without it the halves are
  drawn;
- `rlnGroupName` or `rlnMicrographName`, which names the group of a
  particle. Without either all the particles are one group;
- `rlnPhaseShift` and `rlnNormCorrection`.

The optics group of the first particle gives the pixel size, the box size,
the voltage, the spherical aberration and the amplitude contrast for all
of them. The box has to be even.

The image names are relative to the directory of the STAR file, or to
`--root`. A stack that declares its images as volumes of one section is
read as one of images.

The first reference may be a map of [ab_initio](../ab_initio/), or any map
of the particle at low resolution.

## Running

```
python refine_3d.py particles.star reference.mrc Refine3D/run
```

| Option | Default | Meaning |
|---|---|---|
| `-d`, `--device` | `cpu` | Device computing, as `cpu` or `cuda:0` |
| `-b`, `--batch-size` | 32 | Particles aligned per call |
| `--ini-high` | 60 | Resolution the first reference is filtered to, in angstroms |
| `--healpix-order` | 2 | HEALPix order of the first grid of orientations, whose step is 60 degrees over two to the order |
| `--local-healpix-order` | 4 | HEALPix order from which the search is around the pose of each particle |
| `-s`, `--offset-step` | 2 | First step between shifts, in pixels |
| `-r`, `--offset-range` | 5 | First largest shift from the origin of a particle, in pixels |
| `-k`, `--candidates` | 128 | Hypotheses of the coarse pass refined for each particle, at most |
| `-m`, `--mass` | 0.999 | Posterior probability the hypotheses kept for a particle hold |
| `-t`, `--tau2-fudge` | 1 | Factor on the signal in the prior of the maps, RELION's T |
| `--low-resol-join-halves` | 40 | Resolution below which the two halves are joined, in angstroms, or 0 to keep them apart |
| `--particle-diameter` | the box less the edges of the mask | Diameter of the masks of the particles and of the maps, in angstroms |
| `--firstiter-cc` | off | Take the best cross-correlation in the first iteration |
| `--max-iterations` | 999 | Iterations run at most |
| `--pad` | 2 | Padding of the volumes over the size the particles are compared at |
| `--window` | `linear` | Gridding window: `nearest`, `linear` or `kaiser-bessel` |
| `--seed` | drawn | Seed of the halves and of the perturbations of the search |
| `--limit` | all | Only the first particles |
| `--root` | the STAR file's directory | Directory the image names are relative to |
| `--prefetch` | 4 | Batches read ahead |
| `--in-flight` | 1 | Batches enqueued ahead of the one the device is done with |
| `-j`, `--threads` | one per hardware thread, or `REXLIB_NUM_THREADS` | Threads computing, for the `cpu` device |
| `--io-threads` | 8 | Threads reading the particles |

The files are named as RELION names them, after the prefix:

| File | What it holds |
|---|---|
| `_it001_half1_class001.mrc`, `_it001_half2_class001.mrc` | The half-maps of an iteration |
| `_it001_data.star` | The particles with the pose of their most probable hypothesis, `rlnRandomSubset`, `rlnGroupNumber`, `rlnNormCorrection`, `rlnMaxValueProbDistribution` and `rlnNrOfSignificantSamples` |
| `_it001_half1_model.star`, `_it001_half2_model.star` | The model of a half: `model_general`, `model_classes`, `model_class_1` with `rlnGoldStandardFsc` and `rlnSsnrMap` for each shell, `model_groups` with the scales and `model_optics_group_1` with `rlnSigma2Noise`, in RELION's units |
| `_it001_sampling.star` | The search of the iteration |
| `_half1_class001_unfil.mrc`, `_half2_class001_unfil.mrc` | The half-maps of the last iteration, without prior |
| `_class001.mrc`, `_data.star`, `_model.star`, `_sampling.star` | The map of all the particles, and what the last iteration found |

## What follows RELION, and what does not

The defaults are those of the RELION interface: a first grid of 7.5
degrees, shifts of 1 pixel within 5, local searches from 1.8 degrees, a
padding of 2, a fudge factor of 1 and halves joined below 40 angstroms. So
are the rules that drive the run: the size of an iteration and of its
coarse pass, the first noise spectrum, the prior of the shifts around the
centre of the box and its width, the adaptive pruning between the two
passes, the scales kept within 5 times their median, the resolution as the
last shell where the data weigh more than the prior, the changes of the
poses, the accuracies, when the search gets finer and by how much, and when
the run ends.

It differs where rexlib asks for something else or where RELION does more:

- No symmetry, one class, no helices, tomograms or multi-body refinement.
- All the particles are one optics group, and a half has one noise
  spectrum.
- A local search is a grid of rotation vectors around the pose of each
  particle, not the HEALPix pixels near it. The prior is the same Gaussian
  of the tilt of the viewing direction and of the in-plane angle.
- The orientations of a global search are all as likely: RELION's prior of
  the viewing directions is left out.
- The masked particle is what is compared and what is added to the maps,
  and the mask fills with zeros. RELION adds the particle without mask.
- At most `--candidates` hypotheses of the coarse pass are refined for a
  particle. RELION has no such limit.
- The shells of the padded sums are binned to those of an image for the
  correlation and the prior.
- The solvent of the half-maps is not taken into account in the
  correlation, and there is no post-processing.

## Devices

The same program runs on any device. The batches of a half stream through
three stages, each a generator that starts the work of a batch and hands it
on without waiting for it:

| Stage | Where it runs |
|---|---|
| `read_batches` | The threads of vitrio, `--prefetch` batches ahead |
| `upload` | The copy queue of the device |
| `align` | The compute queue of the device |

The loop in `complete` holds the only wait: for the batch `--in-flight`
places behind the newest one. A batch keeps its memory on the device until
then.

Nothing is read back while the batches of a half run. The sums stay on the
device, and so does what is found for each particle, in a row of its own.
The host reads them once per iteration, where it also does the arithmetic
on shells and on particles that decides the next iteration. The division of
the sums, the prior, the transforms and the masks of the maps are on the
device.

Each reference has a dispatcher of its own, so the copy that the operations
reading slices keep of it leaves the device with it, before the other half
makes its own. The two halves run one after the other for that reason.

A local search reads the particles in the order of their viewing
directions: the half sphere is cut in bands of tilt, walked back and forth
along the rot. The slices of a batch then lie close in the reference and
in the sums, which stay in the caches of whatever device runs it. A global
search extracts the same slices for every batch, and reads the particles in
the order of the file.

The coarse pass asks `match_ctf_slices` for the coarse precision of the
weights of the linear window, since it only ranks the hypotheses.
