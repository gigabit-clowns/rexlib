// SPDX-License-Identifier: GPL-3.0-only

// Tuning knobs of the CPU backend. Every one of them has a default that is
// reasonable on an ordinary desktop processor and may be overridden from the
// build, which is what makes them worth defining rather than writing down at
// the point of use.

// Budget in bytes for the accumulators one reduction tile holds, whatever
// their number, so that a kernel keeping several of them takes a
// proportionally shorter tile and the footprint stays the same. Half of a
// typical first level data cache, leaving the other half to the input
// streaming past.
#ifndef REXLIB_REDUCTION_TILE_BUDGET
	#define REXLIB_REDUCTION_TILE_BUDGET 16384UL
#endif

// Every worker of a threaded reduction holds a tile of its own, on its own
// stack, so this is a per thread cost. At the default it is 16 KB against the
// 8 MB, 1 MB and 512 KB default thread stacks of glibc, MSVC and musl; raising
// it past about 64 KB needs a look at the last of those.
//
// Bounds on the resulting tile. A tile shorter than the minimum stops the
// input reads from streaming, whatever the accumulators cost; one longer than
// the maximum stops fitting.
#ifndef REXLIB_MINIMUM_REDUCTION_TILE_SIZE
	#define REXLIB_MINIMUM_REDUCTION_TILE_SIZE 64UL
#endif

#ifndef REXLIB_MAXIMUM_REDUCTION_TILE_SIZE
	#define REXLIB_MAXIMUM_REDUCTION_TILE_SIZE 4096UL
#endif

// Budget in bytes for the sub-accumulators one run is folded into at a time,
// whatever their number, read the same way the tile budget is: a kernel
// keeping several accumulators takes proportionally fewer lanes.
//
// A run folded into a single accumulator is a chain of dependent operations,
// one every few cycles however wide the vector registers are, because a
// floating point fold is not associative and no compiler may break it. Lanes
// are what break it: the run is dealt out over several sub-accumulators and
// they are merged once at the end. Only a kernel that says its fold may be
// reassociated is folded this way; see has_reassociable_fold.
#ifndef REXLIB_REDUCTION_FOLD_LANE_BUDGET
	#define REXLIB_REDUCTION_FOLD_LANE_BUDGET 256UL
#endif

// Bounds on the resulting lane count. Past the maximum the seeding and the
// merge of the lanes cost more than the independence they add. The minimum
// keeps the arithmetic meaningful for a kernel whose accumulators exceed the
// budget on their own. The budget and the two bounds are guesses.
#ifndef REXLIB_MAXIMUM_REDUCTION_FOLD_LANES
	#define REXLIB_MAXIMUM_REDUCTION_FOLD_LANES 16UL
#endif

#ifndef REXLIB_MINIMUM_REDUCTION_FOLD_LANES
	#define REXLIB_MINIMUM_REDUCTION_FOLD_LANES 2UL
#endif

// Budget in bytes for the accumulators one strip block holds, read the same
// way the two above are.
//
// The tile is indexed by a width settled at run time, so it lives in memory
// and every element folded reads and writes it. A block is a fixed number of
// accumulators taken out of the tile, folded over the reduced axis to
// completion, and put back once: the count is a compile time constant, so the
// loop over it unrolls and the accumulators can stay in registers.
//
// At the default this is a handful of vector registers, which is what the
// same arrangement in PyTorch's vectorized_outer_sum reserves.
#ifndef REXLIB_REDUCTION_STRIP_BLOCK_BUDGET
	#define REXLIB_REDUCTION_STRIP_BLOCK_BUDGET 128UL
#endif

// Bounds on the resulting block. Both values are guesses.
#ifndef REXLIB_MAXIMUM_REDUCTION_STRIP_BLOCK
	#define REXLIB_MAXIMUM_REDUCTION_STRIP_BLOCK 32UL
#endif

#ifndef REXLIB_MINIMUM_REDUCTION_STRIP_BLOCK
	#define REXLIB_MINIMUM_REDUCTION_STRIP_BLOCK 4UL
#endif

// The shortest run worth folding a block at a time.
//
// A block is taken out of the tile and put back once, which pays for itself
// against the read and write per element the tile would otherwise take. What
// it costs is the read of the input, which becomes a walk of a block's width
// down the reduced axis rather than one stretch of the strip. Over a short
// run that walk never gets going, and the block loses more than it saves.
// The value is a guess.
#ifndef REXLIB_MINIMUM_REDUCTION_STRIP_BLOCK_RUN
	#define REXLIB_MINIMUM_REDUCTION_STRIP_BLOCK_RUN 16UL
#endif

// How much of the input one pass over the blocks of a strip may span, in
// bytes.
//
// Blocking the accumulators turns the walk of the reduced axis inside out:
// each block walks the whole of it before the next one starts, so the input
// is read a block's width at a time rather than a strip's. That is the access
// pattern a narrow block gathers on, and it is why a reduction over a large
// operand suffers from it. Bounding what one pass spans keeps the rows a
// block re-walks in cache while the passes themselves stay sequential.
//
// Half of a small second level cache, so that a machine with less than this
// one degrades rather than thrashes.
#ifndef REXLIB_REDUCTION_STRIP_PASS_BUDGET
	#define REXLIB_REDUCTION_STRIP_PASS_BUDGET 262144UL
#endif

// The fewest elements a slab of a scan holds for the scan to go slab by
// slab.
//
// A scan along an axis that is not the most local one computes a slab, the
// elements at one position along the axis, from the slab before it. The
// operand is then read once and in order, and the elements of a slab do not
// wait for one another. The other way is line by line: every element of a
// line waits for the one before it, and the operand is read once per element
// of a slab.
//
// A step from a slab to the next has a fixed cost, which a slab of very few
// elements does not repay. The value is a guess of where that is. It is not
// tuned to any machine.
#ifndef REXLIB_MINIMUM_SCAN_SLAB_SIZE
	#define REXLIB_MINIMUM_SCAN_SLAB_SIZE 4UL
#endif

// The fewest bytes of a slab one thread takes when the threads share the
// slabs of a scan.
//
// Each thread scans its own part of every slab, from the first slab to the
// last. At every slab the two ends of a part share a cache line with the
// part of another thread, so a part should hold many more lines than
// those. The value is a guess, sixteen cache lines of 64 bytes. It is not
// tuned to any machine.
#ifndef REXLIB_MINIMUM_SCAN_BLOCK_BYTES
	#define REXLIB_MINIMUM_SCAN_BLOCK_BYTES 1024UL
#endif

// The contiguous elements a top selection tests together before it looks at
// any of them alone.
//
// Nearly every element of a long line is left out. A group is asked whether
// any of its elements is to be kept, which takes no branch for each of them,
// and a group with one is then walked element by element. A longer group is
// walked more often. The value is a guess. It is not tuned to any machine.
#ifndef REXLIB_TOP_SELECTION_GROUP_SIZE
	#define REXLIB_TOP_SELECTION_GROUP_SIZE 16UL
#endif

// The elements of a line a merge sort arranges by insertion, before it
// merges any.
//
// An insertion sort takes a number of steps that grows with the square of
// the elements, but moves them within a few cache lines and makes no call.
// The value is a guess of where merging starts to pay. It is not tuned to
// any machine.
#ifndef REXLIB_MERGE_SORT_RUN_SIZE
	#define REXLIB_MERGE_SORT_RUN_SIZE 16UL
#endif

// The bytes of the lines that a sort gathers together at one position of
// the axis, when the lines are not contiguous.
//
// Neighbouring lines then share the cache lines the axis steps through, so
// gathering them together reads each cache line once. The value is the
// size of the cache line of most processors.
#ifndef REXLIB_SORT_BLOCK_BYTES
	#define REXLIB_SORT_BLOCK_BYTES 64UL
#endif

// The runs of a slab that are scanned together, from the first slab to the
// last, before the next ones are.
//
// A slab that is one stretch of memory is one run. A slab of a view may be
// many, and their places are kept on the stack while they are scanned. The
// value is a guess.
#ifndef REXLIB_MAXIMUM_SCAN_BLOCK_RUNS
	#define REXLIB_MAXIMUM_SCAN_BLOCK_RUNS 64UL
#endif

// pocketfft re-derives the twiddle factors of a transform every time it is
// asked for one unless it is allowed to remember them. A program is built
// once and run many times, so without this every run would pay for a plan it
// had already made. The cache is a bounded, mutex guarded set of function
// local statics inside pocketfft itself.
#ifndef REXLIB_POCKETFFT_CACHE_SIZE
	#define REXLIB_POCKETFFT_CACHE_SIZE 16UL
#endif

// How much elementwise work a thread has to be given for waking it to pay for
// itself: the hand-off, the cache line the two threads either side of a chunk
// boundary share, and the join. A loop below one of these runs on the calling
// thread alone. The value is a guess.
//
// Stated in elementwise operations, so that a loop whose iteration costs more
// than one of them divides it down rather than inventing a unit of its own: a
// reduction's surviving element costs as many as it folds, and a matmul batch
// element costs a whole matrix product. See grain_for_cost.
//
// This is the default. It may be overridden at run time through the
// REXLIB_PARALLEL_GRAIN_SIZE environment variable, which is what lets a test
// suite of small operands reach the threaded paths at all.
#ifndef REXLIB_PARALLEL_GRAIN_SIZE
	#define REXLIB_PARALLEL_GRAIN_SIZE 32768UL
#endif

// The bytes of the accumulators one tile of a slice insertion may take: a
// tile is the part of the volume a thread holds while it inserts into it.
// The value is a guess.
#ifndef REXLIB_SLICE_INSERTION_TILE_BYTE_BUDGET
	#define REXLIB_SLICE_INSERTION_TILE_BYTE_BUDGET 1048576UL
#endif

// The number of tiles a slice insertion cuts the volume into per thread, at
// least. The value is a guess.
#ifndef REXLIB_SLICE_INSERTION_TILES_PER_THREAD
	#define REXLIB_SLICE_INSERTION_TILES_PER_THREAD 8UL
#endif

// The bytes the summed slices of a slice insertion may take at a time. The
// slices that share a transform are summed before they are inserted; the
// sums of as many transforms as fit are made, and then inserted, in turn.
#ifndef REXLIB_SLICE_INSERTION_SUM_BYTE_BUDGET
	#define REXLIB_SLICE_INSERTION_SUM_BYTE_BUDGET 67108864UL
#endif

// The bytes the transfer images of a slice matching may take when they are
// computed once for the whole call. Beyond it every thread computes the
// image it is matching against.
#ifndef REXLIB_SLICE_MATCHING_TRANSFER_BYTE_BUDGET
	#define REXLIB_SLICE_MATCHING_TRANSFER_BYTE_BUDGET 67108864UL
#endif

// The bytes the sums of the reduced slices of a slice matching may take at
// a time. The slices reduced into a kept one are summed apart, as many at a
// time as fit, and their sums are then added in the order of the slices.
#ifndef REXLIB_SLICE_MATCHING_SUM_BYTE_BUDGET
	#define REXLIB_SLICE_MATCHING_SUM_BYTE_BUDGET 67108864UL
#endif

// The number of reduced slices a slice matching sums at a time per thread,
// at most. A guess: enough for slices of uneven cost to even out over the
// threads, and few enough for their sums to stay in the caches.
#ifndef REXLIB_SLICE_MATCHING_SLICES_PER_THREAD
	#define REXLIB_SLICE_MATCHING_SLICES_PER_THREAD 8UL
#endif
