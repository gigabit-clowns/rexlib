# Ab initio reconstruction

Makes a first map of the particles of a RELION STAR file without a
reference, as RELION's InitialModel job does
(`relion_refine --grad --denovo_3dref`): stochastic gradient descent on
mini-batches of particles, with the adaptive moments of RELION's VDAM. It
follows what RELION does, not its arithmetic, with the operations of rexlib
alone.

The map starts as random blobs at low resolution. Every iteration aligns a
mini-batch of particles to the map, in a global search, and moves the map
a step toward what those particles add up to. The mini-batches grow and the
steps shrink along the run, and the map gains resolution as the
mini-batches can tell more of it from noise.

## The first map

As RELION, from the first 1000 particles of the order they are read in:

1. `rexlib.em.insert_ctf_slices` adds them up at orientations drawn at
   random, which gives a map with the density of the particle and no
   shape. The same pass gives the first noise spectrum: the mean power of
   the particles in each frequency shell
   (`rexlib.em.half_spectrum_radial_average_2d`) minus the power of their
   mean.
2. That map, filtered to 0.07 cycles per pixel, gives two sets of 40
   Gaussian blobs their heights. The blobs are drawn on the host, once,
   and the second set is taken off the first.
3. The blobs are filtered again and masked.

## An iteration

Before the particles, on the host:

1. The sizes. The particles are compared 10 shells beyond the resolution
   (`fine`), and the coarse pass at what its angular step tells apart across
   the particle (`coarse`). The particles are cropped to those sizes in
   Fourier space, and the map, its moments and the sums of the mini-batch
   hold the frequencies of `fine` only. An iteration at low resolution
   costs what its resolution needs, not what the box does.
2. The search: a HEALPix grid of viewing directions times the in-plane
   angles, and a grid of shifts, both turned by a random fraction of their
   step.
3. The reference: the map is taken to real space (`rexlib.irfft3`),
   divided twice by the transform of the gridding window
   (`rexlib.em.correct_gridding_3d`), once for the sums it comes from and
   once for the slices read from it, and taken back (`rexlib.rfft3`).

For every batch of the mini-batch, on the device:

4. The particles are masked, taken to Fourier space (`rexlib.rfft2`),
   cropped (`rexlib.em.resize_half_spectrum_2d`) and moved by the origins
   of their rows (`rexlib.em.translate_half_spectrum_2d`).
5. The coarse pass: `rexlib.em.match_ctf_slices` scores every particle at
   every orientation and shift, on top of the prior of the shifts.
6. The candidates: `rexlib.top_k`, `rexlib.logsumexp` and
   `rexlib.cumulative_sum` keep the hypotheses that hold `--mass` of the
   posterior probability of a particle, and `rexlib.take_along_axis`
   gathers them.
7. The fine pass: every candidate is refined into 8 orientations
   (`rexlib.matmul`) and 4 shifts, scored at the size of the iteration.
   `rexlib.softmax` gives their posterior probabilities.
8. `rexlib.em.insert_ctf_slices` adds the particle to the sums of its half
   of the mini-batch at every hypothesis, weighted by its probability, and
   `rexlib.em.correlate_ctf_slices` compares it with its projections shell
   by shell. The row of the particle takes its best pose, and its origin
   moves by the shift found.

After the batches, on the device:

9. The step of each half: its numerator less its denominator times the
   map, over the denominator. That is the map of its particles minus the
   map.
10. The moments. The first moment of a half is a running mean of its
    steps, and the second a running mean of how far the steps of the two
    halves are apart, against their mean. The step taken is the mean of the
    first moments over the root of the second.
11. The update. Each frequency shell trusts the step by what the two halves
    agree on: the mean amplitude of the map against that of the difference
    between the first moments
    (`rexlib.em.half_spectrum_radial_average_3d`). The map moves by the
    step size times the step it trusts, shrinks by the step size times what
    it does not (`rexlib.em.radial_half_spectrum_3d` spreads both over the
    spectrum), and is masked in real space.

rexlib has no operation for steps 9 to 11, so they are elementwise
operations on whole spectra, about 50 of them, once per iteration. They
never leave the device.

Only then the host reads sums back, a value for each frequency shell and
three for the mini-batch:

12. The noise spectrum, from the squared differences between the particles
    and their projections, and the width of the prior of the shifts, from
    the origins. Both move a tenth of the way to what the mini-batch gives.
13. How much a mini-batch weighs against the map in each shell: the mean
    of the denominator of the first half times the mean power of the map
    and the factor on the signal. The resolution of the next iteration is
    the last shell before it weighs less.

Every `--write-every` iterations the accuracy of the poses is estimated as
in [refine_3d](../refine_3d/), and the grid of orientations gets finer when
the resolution has stopped improving and the grid is coarser than what the
data tell apart, up to `--finest-healpix-order`.

## The schedule

As RELION's, over `--iterations` iterations:

| Phase | Iterations | Mini-batch | Step size | Factor on the signal |
|---|---|---|---|---|
| First | 30 percent | `--ini-subset` | 0.9 | 1 |
| Middle | 50 percent | grows from one to the other | falls to 0.5 along a sigmoid | rises to `--tau2-fudge` along a faster sigmoid |
| Last | 20 percent | `--fin-subset` | 0.5 | `--tau2-fudge` |

The particles are read in one random order, again and again, and a
mini-batch is the next particles of that order: every particle is used as
often as any other. The batches of that order go to one half and the other
in turn, so a particle is always in the same half.

## Data

A RELION STAR file with a `particles` and an `optics` table. The particles
need `rlnImageName`, `rlnDefocusU`, `rlnDefocusV` and `rlnDefocusAngle`,
and optionally `rlnPhaseShift`. Their orientations and origins are not
read: every origin starts at the centre of the box. The optics group of the
first particle gives the pixel size, the box size, the voltage, the
spherical aberration and the amplitude contrast for all of them. The box
has to be even.

The image names are relative to the directory of the STAR file, or to
`--root`. A stack that declares its images as volumes of one section is
read as one of images.

Give `--particle-diameter`. The mask is all that tells a map without a
reference where the particle ends, and the blobs of the first map are
drawn within it. The default, nearly the whole box, suits only a particle
that fills its box.

## Running

```
python ab_initio.py particles.star InitialModel/run --particle-diameter 200
```

| Option | Default | Meaning |
|---|---|---|
| `-d`, `--device` | `cpu` | Device computing, as `cpu` or `cuda:0` |
| `-b`, `--batch-size` | 32 | Particles aligned per call |
| `-i`, `--iterations` | 200 | Mini-batches the map is updated with |
| `--ini-subset` | half a percent of the particles, between 200 and 5000 | Particles of a mini-batch in the first iterations |
| `--fin-subset` | a tenth of the particles, between 1000 and 50000 | Particles of a mini-batch in the last iterations |
| `--healpix-order` | 1 | HEALPix order of the first grid of orientations, whose step is 60 degrees over two to the order |
| `--finest-healpix-order` | 3 | HEALPix order the grid of orientations is refined up to |
| `-s`, `--offset-step` | 2 | First step between shifts, in pixels |
| `-r`, `--offset-range` | 6 | First largest shift from the origin of a particle, in pixels |
| `-k`, `--candidates` | 100 | Hypotheses of the coarse pass refined for each particle, at most |
| `-m`, `--mass` | 0.999 | Posterior probability the hypotheses kept for a particle hold |
| `-t`, `--tau2-fudge` | 4 | Factor on the signal the run ends with, RELION's T |
| `--particle-diameter` | the box less the edges of the mask | Diameter of the masks of the particles and of the map, in angstroms |
| `--write-every` | 10 | Iterations between the files written, and between the updates of the search |
| `--pad` | 1 | Padding of the volumes over the size the particles are compared at |
| `--window` | `linear` | Gridding window: `nearest`, `linear` or `kaiser-bessel` |
| `--seed` | drawn | Seed of the order of the particles, of the first map and of the perturbations of the search |
| `--limit` | all | Only the first particles |
| `--root` | the STAR file's directory | Directory the image names are relative to |
| `--prefetch` | 4 | Batches read ahead |
| `--in-flight` | 1 | Batches enqueued ahead of the one the device is done with |
| `-j`, `--threads` | one per hardware thread, or `REXLIB_NUM_THREADS` | Threads computing, for the `cpu` device |
| `--io-threads` | 8 | Threads reading the particles |

The files are named as RELION names them, after the prefix, every
`--write-every` iterations and after the last:

| File | What it holds |
|---|---|
| `_it010_class001.mrc` | The map, with the box of the particles |
| `_it010_data.star` | The particles with the pose last found for each, `rlnMaxValueProbDistribution` and `rlnNrOfSignificantSamples`. A particle no mini-batch held yet has angles of 0 |
| `_it010_model.star` | `model_general`, `model_classes`, `model_class_1` with `rlnSsnrMap` for each shell and `model_optics_group_1` with `rlnSigma2Noise`, in RELION's units |
| `initial_model.mrc`, beside them | The last map |

The map has the hand the run fell into, which is the right one half of the
time, as with any reconstruction without a reference. It is a first
reference for [refine_3d](../refine_3d/).

## What follows RELION, and what does not

The defaults are those of the InitialModel job: 200 iterations, a first
grid of 15 degrees, shifts of 1 pixel within 6, a padding of 1, a fudge
factor of 4, no scales and no norms. So are the first map, the schedule,
the moments and their decays of 0.9 and 0.999, the trust of each shell, the
floor of the divisor of a step, the running means of the model, the
resolution and the rule that makes the search finer.

It differs where rexlib asks for something else or where RELION does more:

- One class and no symmetry. RELION's job also aligns the symmetry axes of
  the last map, which a map without symmetry does not need.
- A mini-batch is the next particles of one random order. RELION draws
  each one anew.
- The orientations of the first map are uniform over the sphere.
- The halves of a mini-batch are its batches in turn, not its particles.
- The map and its moments are kept as cropped spectra, so a frequency
  beyond the size of an iteration is dropped, where RELION leaves it as it
  was.
- The masked particle is what is compared and what is added to the sums,
  and the mask fills with zeros.
- At most `--candidates` hypotheses of the coarse pass are refined for a
  particle.
- All the particles are one optics group, with one noise spectrum.

## Devices

The same program runs on any device. The batches stream through three
stages, each a generator that starts the work of a batch and hands it on
without waiting for it:

| Stage | Where it runs |
|---|---|
| `read_epochs` | The threads of vitrio, `--prefetch` batches ahead |
| `upload` | The copy queue of the device |
| `align` | The compute queue of the device |

The stream of batches never ends: an iteration draws the batches of its
mini-batch from it, and the reading goes on while the device updates the
map and the host sets the next iteration. The loop in `complete` holds the
only wait of an iteration: for the batch `--in-flight` places behind the
newest one. A batch keeps its memory on the device until then.

What is known of every particle stays on the device, a row for each in the
order they are read in: its origin, its best pose and the probability of
that pose. A batch is a run of consecutive rows, which it reads and writes
through views. The host reads the rows only to write a STAR file.

The reference of an iteration has a dispatcher of its own, so the copy that
the operations reading slices keep of it leaves the device with it.

The coarse pass asks `match_ctf_slices` for the coarse precision of the
weights of the linear window, since it only ranks the hypotheses.
