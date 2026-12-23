# Extract particles

Crops a box around each picked coordinate, normalizes it and stores it in
an MRC stack. Writes a STAR file of the particles that RELION reads.
Batches stream through three stages: one batch is being read while the
batches before it are normalized and written.

1. vitrio crops the boxes of a batch out of its micrograph, on its thread
   pool, into a rexlib array that `rexlib.full` fills with NaN. The part
   of a box that reaches past the edge of the micrograph stays NaN.
2. `rexlib.em.standardize_background_2d` normalizes the batch. The
   background of a box is the set of pixels farther than the background
   radius from its centre. The mean of the background is subtracted from
   the box, and the box is divided by the background's standard deviation.
   Pixels that are NaN, or beyond the dust thresholds, become standard
   normal noise. Each particle's row in the output keys its noise, so
   the noise is the same whatever the batching or the number of threads.
3. vitrio writes the batch to its stack, on the same thread pool.

The pixels stay in arrays rexlib allocates, which vitrio reads into and
writes from, so they are never copied between the stages.

The program always computes on the CPU, and has no option for a device:
reading and writing bound it, not the computation.

Inside the micrograph, the result matches RELION's extraction with
`--norm --no_ramp`. The example subtracts the background's mean, not a
fitted ramp, and it does not invert the contrast.

## Data

The STAR files of a RELION 3.1 or later project:

- The micrographs, with their `micrographs` and `optics` tables, such as
  `CtfFind/job003/micrographs_ctf.star`.
- The coordinates, given in one of two ways:
  - RELION 4 and later: a STAR file whose `coordinate_files` table pairs
    each `rlnMicrographName` with its `rlnMicrographCoordinates`, such as
    `AutoPick/job006/autopick.star`.
  - RELION 3.1: a `coords_suffix<suffix>` file, such as
    `AutoPick/job006/coords_suffix_autopick.star`. Each coordinate file is
    then named after its micrograph, as RELION names it: the coordinates
    of `MotionCorr/job002/Movies/mic.mrc` are in
    `AutoPick/job006/Movies/mic_autopick.star`. A micrograph without a
    coordinate file has no particles.

  The coordinate files are STAR files with `rlnCoordinateX` and
  `rlnCoordinateY`, in pixels of the micrograph.

A coordinate is truncated to a whole pixel and lands at `box_size // 2`
within its box, as in RELION. The particles keep the columns of their
coordinate file and of their micrograph. The optics groups gain the
image pixel size, size and dimensionality.

Paths are used as the STAR files spell them, so run the script from the
RELION project directory.

## Running

```
python extract_particles.py -m CtfFind/job003/micrographs_ctf.star \
    -c AutoPick/job006/autopick.star -o Extract/particles.star -b 256
```

| Option | Default | Meaning |
|---|---|---|
| `-m`, `--micrographs` | required | STAR file of the micrographs |
| `-c`, `--coordinates` | required | STAR file listing the coordinate files, or RELION 3.1's `coords_suffix` file |
| `-o`, `--output` | required | STAR file of the particles |
| `-b`, `--box-size` | required | Side of the box, in pixels |
| `-r`, `--background-radius` | 3/8 of the box | Radius of the circle the background lies outside of, in pixels |
| `--white-dust` | none | Standard deviations above the mean beyond which a pixel becomes noise |
| `--black-dust` | none | Standard deviations below the mean beyond which a pixel becomes noise |
| `--stack-file` | the output with `.mrcs` | Stack every particle goes to |
| `--stack-dir` | | Directory to write a stack per micrograph to, instead |
| `--data-type` | `float32` | Data type of the stacks: `float32` or `float16` |
| `-j`, `--threads` | one per hardware thread, or `REXLIB_NUM_THREADS` | Threads computing |
| `--io-threads` | the number of CPUs | Threads reading and writing |

The default background radius is RELION's default: a background circle
whose diameter is 75% of the box. The particles are read and normalized
in float32, and converted to the data type of the stacks as they are
written.
