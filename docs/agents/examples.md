# Examples

What a program under `examples/` follows. Where an example lives and how
one is added is in `examples/README.md`.

## Command line

A program takes UNIX options, each with a short form and a long one,
hyphenated: `-o`, `--output`. Being compatible with RELION means reading
and writing its files, not taking its options. Alternatives that exclude
each other are the flags of one exclusive group, one of them the default.

## Checks

The examples are not run in CI. ruff checks them as it checks every other
Python file.

## Measuring a map

A map is never scored against the reference its particles were aligned to:
the agreement holds the bias as well as the signal. A check randomises the
phases of the reference beyond a shell, and reports the signal and the bias
apart.
