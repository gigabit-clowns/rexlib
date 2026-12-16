# Examples

What a program under `examples/` follows. Where an example lives and how
one is added is in `examples/README.md`.

## Command line

A program takes UNIX options, each with a short form and a long one,
hyphenated: `-o`, `--output`. Being compatible with RELION means reading
and writing its files, not taking its options. Alternatives that exclude
each other are the flags of one exclusive group, one of them the default.

## Devices

An example that computes with rexlib takes the device as `-d`, `--device`,
`cpu` by default, and runs on any. What the host makes for the device goes
through arrays rexlib allocated with the host affinity, which the device
copies from asynchronously and which the CPU shares, and then `to_device`.
Constants and accumulators are made on the device. The copies go through a
queue of their own. Nothing is read back inside a loop, the loop bounds how
far the host runs ahead of the device with `rexlib.wait`, and its timings
say what the host waited for, not what the device did.

## Checks

The examples are not run in CI. ruff checks them as it checks every other
Python file.

## Measuring a map

A map is never scored against the reference its particles were aligned to:
the agreement holds the bias as well as the signal. A check randomises the
phases of the reference beyond a shell, and reports the signal and the bias
apart.
