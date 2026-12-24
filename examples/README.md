# Examples

Programs that use rexlib for a whole task, from reading the data to writing
the result. Each one is a directory of its own, under the language it is
written in.

| Example | What it does |
|---|---|
| [python/ab_initio](python/ab_initio/) | Makes a first map of the particles of a RELION STAR file without a reference, as RELION's InitialModel job: stochastic gradient descent on mini-batches, with a global search of the poses in a coarse and a fine pass |
| [python/expectation_maximization](python/expectation_maximization/) | Runs one expectation-maximization iteration on the particles of a RELION STAR file: a global search of their poses against a reference map, in a coarse and a fine pass, and the next map |
| [python/extract_particles](python/extract_particles/) | Extracts normalized particles from micrographs at RELION coordinates, into MRC stacks and a STAR file |
| [python/reconstruct](python/reconstruct/) | Reconstructs a volume from the particles of a RELION STAR file by direct Fourier inversion |
| [python/refine_3d](python/refine_3d/) | Refines a map against the particles of a RELION STAR file, as RELION's auto-refine: two independent halves, iterations of expectation and maximization, and a search of the poses that gets finer, then local, until it is finer than the data tell apart |

## Running the Python examples

The Python examples import rexlib and the packages of the `examples`
dependency group of `pyproject.toml`. From a checkout, with uv:

```
uv sync --group examples
uv run python examples/python/reconstruct/reconstruct.py --help
```

`uv sync` builds rexlib from the checkout. With rexlib already installed,
`pip install --group examples` (pip 25.1 or later), run from the root of
the checkout, installs the rest.

## Adding an example

- A Python example is a directory `python/<name>/`, and a C++ one
  `cpp/<name>/`, named after what it does. It holds the program and a
  `README.md` that says what it does, what data it reads and how to run it.
- Its files start with the SPDX line, as every source file does.
  `ruff check .` covers the Python examples.
- A package a Python example imports beyond rexlib goes in the `examples`
  dependency group, pinned as the other groups are.
- A C++ example is a CMake project of its own, built against an installed
  rexlib, as `tests/install/consumer/` is.
- The example gets a row in the table above.
