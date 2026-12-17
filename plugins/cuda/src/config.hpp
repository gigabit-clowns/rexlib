// SPDX-License-Identifier: GPL-3.0-only

#pragma once

/// Alignment at which device memory accesses coalesce into as few transactions
/// as the hardware can manage. Reported to callers as the layout to aim for.
#ifndef REXLIB_CUDA_COALESCE_ALIGN_BYTES
	#define REXLIB_CUDA_COALESCE_ALIGN_BYTES 256UL
#endif

/// Alignment that the CUDA allocation entry points guarantee for whatever they
/// return.
#ifndef REXLIB_CUDA_ALLOCATION_ALIGN_BYTES
	#define REXLIB_CUDA_ALLOCATION_ALIGN_BYTES 256UL
#endif

/// Strictest alignment the caching allocators can satisfy. Every allocation
/// size is rounded up to it, so that splitting a block never leaves the
/// remainder misaligned. Raising it above what the driver guarantees makes the
/// heaps over-allocate and align their base by hand.
#ifndef REXLIB_CUDA_CACHING_ALLOCATOR_MAX_ALIGNMENT_BYTES
	#define REXLIB_CUDA_CACHING_ALLOCATOR_MAX_ALIGNMENT_BYTES 256UL
#endif

/// Smallest heap a caching allocator ever requests from the driver. A first
/// allocation of a handful of bytes still pays this, which is what keeps the
/// following thousand from reaching the driver at all.
#ifndef REXLIB_CUDA_CACHING_ALLOCATOR_MIN_HEAP_BYTES
	#define REXLIB_CUDA_CACHING_ALLOCATOR_MIN_HEAP_BYTES (2UL << 20)
#endif

/// Largest heap a caching allocator ever requests from the driver. The pool
/// keeps growing past it by adding heaps, rather than by asking for one huge
/// contiguous region the driver is increasingly unlikely to find.
#ifndef REXLIB_CUDA_CACHING_ALLOCATOR_MAX_HEAP_BYTES
	#define REXLIB_CUDA_CACHING_ALLOCATOR_MAX_HEAP_BYTES (1UL << 30)
#endif

/// Allocations of at least this size get a heap of their own, sized exactly to
/// the request. They are never split, so the whole heap goes back to the driver
/// as soon as the allocation is released and the pool is trimmed.
#ifndef REXLIB_CUDA_CACHING_ALLOCATOR_LARGE_ALLOCATION_BYTES
	#define REXLIB_CUDA_CACHING_ALLOCATOR_LARGE_ALLOCATION_BYTES (64UL << 20)
#endif

/// Number of command queues a buffer can be used on before the caching
/// allocator's record of them stops fitting inline and reaches the heap.
#ifndef REXLIB_CUDA_CACHING_ALLOCATOR_SMALL_QUEUE_COUNT
	#define REXLIB_CUDA_CACHING_ALLOCATOR_SMALL_QUEUE_COUNT 16UL
#endif

/// Most axes a layout keeps when it is handed to a kernel, after its axes are
/// merged where they can be. A guess: what the kernel parameters cost grows
/// with it, and it keeps them well under the 4 KB every architecture accepts.
/// The axes beyond it are walked on the host, one launch per position.
#ifndef REXLIB_CUDA_MAX_KERNEL_RANK
	#define REXLIB_CUDA_MAX_KERNEL_RANK 16UL
#endif

/// Most axes of the core of an operand that a kernel steps through itself,
/// in a lookup or a batched-core program. Three: the cores of the library's
/// operations are lines, images and volumes, as core's batched-core plan
/// requires of a core of its own, and every core reaches the kernel by
/// value.
#ifndef REXLIB_CUDA_MAX_CORE_RANK
	#define REXLIB_CUDA_MAX_CORE_RANK 3UL
#endif

/// Threads in each block of an elementwise launch. A guess: a multiple of the
/// warp that leaves room for several blocks on each multiprocessor.
#ifndef REXLIB_CUDA_BLOCK_SIZE
	#define REXLIB_CUDA_BLOCK_SIZE 256U
#endif

/// Blocks an elementwise launch gives each multiprocessor at most, past which
/// a thread takes more than one element instead. A guess: enough blocks to
/// keep a multiprocessor busy, so that a large launch fills the device once.
#ifndef REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR
	#define REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR 8U
#endif

/// Elements of the cores a block of a core map takes at a time: a span of
/// one core when it holds at least this many, otherwise as many whole cores
/// as reach it, at most REXLIB_CUDA_BLOCK_SIZE. Measured on an RTX A500,
/// float32: 2048 and 8192 gave ctf_2d over 1000 images of 256 at 90 and 89
/// GB/s, and ctf_1d over 10^5 signals of 256 at 83 and 85.
#ifndef REXLIB_CUDA_CORE_MAP_ITEM_SIZE
	#define REXLIB_CUDA_CORE_MAP_ITEM_SIZE 2048U
#endif

/// Elements of a core a thread of a core map walks after building its map,
/// when the batch lies closer in memory than the core. A guess.
#ifndef REXLIB_CUDA_CORE_MAP_CHUNK
	#define REXLIB_CUDA_CORE_MAP_CHUNK 64U
#endif

/// Elements each thread of a reduction folds in one work item, unless the
/// reduction needs larger chunks to stay within
/// @ref REXLIB_CUDA_REDUCTION_THREADS. A guess: enough to pay for the
/// accumulator each chunk leaves in scratch.
#ifndef REXLIB_CUDA_REDUCTION_CHUNK
	#define REXLIB_CUDA_REDUCTION_CHUNK 256U
#endif

/// Threads past which a reduction stops cutting its runs into more chunks.
/// A guess: more than any current device runs at once, so that a reduction
/// with few outputs still fills one, while the scratch a split takes stays
/// bounded whatever the device.
#ifndef REXLIB_CUDA_REDUCTION_THREADS
	#define REXLIB_CUDA_REDUCTION_THREADS (1U << 17)
#endif

/// Bytes of device scratch past which a radial average of half spectra
/// takes its batch elements in groups
/// (`em/skeletons/half_spectrum_radial/`): 16 bytes per batch element, slab
/// and shell. A guess: 31 volumes of 512 at a time, and far less than
/// the 4 GB of the smallest card.
#ifndef REXLIB_CUDA_HALF_SPECTRUM_RADIAL_SCRATCH_BYTES
	#define REXLIB_CUDA_HALF_SPECTRUM_RADIAL_SCRATCH_BYTES (64UL << 20)
#endif

/// Bytes of device scratch past which an insertion of slices takes its
/// slices in runs (`em/skeletons/central_slice/`): per accumulator pair and
/// slice, the prepared slice (three reals an element), its row bases, its
/// inserted shells and its geometry. A guess: 400 slices of 128 in
/// complex64 at a time. A run holds at least one slice of each accumulator
/// pair, so with many pairs it takes more than this.
#ifndef REXLIB_CUDA_SLICE_INSERTION_SCRATCH_BYTES
	#define REXLIB_CUDA_SLICE_INSERTION_SCRATCH_BYTES (256UL << 20)
#endif

/// Bytes of device scratch past which a matching of slices takes its
/// hypotheses in runs (`em/skeletons/central_slice/`): the slices of a
/// run, the prepared images, and per hypothesis and part of a slice a
/// partial sum. A guess, as that of the insertion. A run holds at least a
/// tile of orientations with a row group of images, so with many shifts it
/// takes more than this.
#ifndef REXLIB_CUDA_SLICE_MATCHING_SCRATCH_BYTES
	#define REXLIB_CUDA_SLICE_MATCHING_SCRATCH_BYTES (256UL << 20)
#endif

/// Samples of a slice a block of a matching of slices sums in the real
/// type of the operands before the sums are added in double, a multiple
/// of 16. The scores depend on it, and not on the device. On an A500, with
/// 8 images, 1024 orientations and slices of 128, the product took 7.3 ms
/// with 512, 5.9 with 1024, 5.5 with 2048 and 6.6 with a slice whole at 32
/// shifts an image, and 1.15, 1.19, 1.25 and 1.73 at one.
#ifndef REXLIB_CUDA_SLICE_MATCHING_PART_SAMPLES
	#define REXLIB_CUDA_SLICE_MATCHING_PART_SAMPLES 1024UL
#endif

/// Elements of a line at most for which one warp selects the line whole,
/// sorting it in registers, at most 256: the warp sorts 32, 64, 128 or 256
/// slots, the fewest that hold the line. A guess: a line this short gives
/// a block too little to share.
#ifndef REXLIB_CUDA_TOP_SELECTION_WARP_LENGTH
	#define REXLIB_CUDA_TOP_SELECTION_WARP_LENGTH 256U
#endif

/// Entries a block holds in shared memory while it selects: the elements it
/// keeps and those waiting to be merged among them. A multiple of
/// REXLIB_CUDA_BLOCK_SIZE. A guess: a sort of this many entries of 16 bytes
/// fits in 32 KB, which leaves room for two blocks on each multiprocessor.
#ifndef REXLIB_CUDA_TOP_SELECTION_RUN_CAPACITY
	#define REXLIB_CUDA_TOP_SELECTION_RUN_CAPACITY 2048U
#endif

/// Entries a block holds while it selects when it keeps few enough that a
/// tile of 4 candidates a thread fits after them: k ≤ 256 for 1280. A
/// multiple of REXLIB_CUDA_BLOCK_SIZE, below
/// REXLIB_CUDA_TOP_SELECTION_RUN_CAPACITY. Measured on an RTX A500: a merge
/// costs what it holds, and 1280 lifts one line of 2^24 float32 from 68 to
/// 80 GB/s at k = 1 and 1000 lines of 10^5 from 27 to 42 GB/s at k = 64.
#ifndef REXLIB_CUDA_TOP_SELECTION_SMALL_RUN_CAPACITY
	#define REXLIB_CUDA_TOP_SELECTION_SMALL_RUN_CAPACITY 1280U
#endif

/// Elements kept at most by a block; a selection keeping more sorts. At
/// most REXLIB_CUDA_TOP_SELECTION_RUN_CAPACITY less a tile of 4 candidates
/// a thread.
/// A guess: half the entries of a block, so that each merge takes in at
/// least as many waiting elements as it keeps.
#ifndef REXLIB_CUDA_TOP_SELECTION_MAX_KEPT
	#define REXLIB_CUDA_TOP_SELECTION_MAX_KEPT 1024U
#endif

/// Blocks of a selection's block kernel each multiprocessor holds at once,
/// which its launch bounds guarantee. A pass cuts its lines into at most
/// this many partitions for each multiprocessor of the device, one wave:
/// each partition merges its entries at least twice, so fewer partitions
/// cost fewer merges. On an RTX A500, 16 multiprocessors, one line of 2^24
/// float32 read at 47, 68, 50, 59, 45 and 35 GB/s with 16, 32, 48, 64, 128
/// and 256 partitions at k = 1.
#ifndef REXLIB_CUDA_TOP_SELECTION_BLOCKS_PER_MULTIPROCESSOR
	#define REXLIB_CUDA_TOP_SELECTION_BLOCKS_PER_MULTIPROCESSOR 2U
#endif

/// Candidates a partition of a line holds at least, whatever the elements
/// kept. Measured on an RTX A500: every partition merges at least twice,
/// when its entries first fill and at its end, so a partition reads many
/// times a block's entries; 65536 took one line of 2^24 float32 from 15 to
/// 19 GB/s and 64 lines along an outer axis from 7 to 20 over 8192.
#ifndef REXLIB_CUDA_TOP_SELECTION_MIN_PARTITION
	#define REXLIB_CUDA_TOP_SELECTION_MIN_PARTITION 65536U
#endif

/// Candidates a partition holds at least for each element kept. At least 2,
/// so that each pass over the runs of a line cuts them. A guess: each pass
/// cuts the candidates by this, so that a few passes merge any line.
#ifndef REXLIB_CUDA_TOP_SELECTION_KEPT_RATIO
	#define REXLIB_CUDA_TOP_SELECTION_KEPT_RATIO 8U
#endif

/// Bytes of scratch a selection by sorting stages its entries in at most,
/// past which it sorts its lines in groups. A guess: a fraction of a small
/// device's memory. A line larger than this is still sorted whole.
#ifndef REXLIB_CUDA_TOP_SELECTION_MAX_SORT_BYTES
	#define REXLIB_CUDA_TOP_SELECTION_MAX_SORT_BYTES (256UL << 20)
#endif

/// Most voxels along each axis that a gridding window of a slice extraction
/// weighs: a Kaiser-Bessel window of half-width up to 4. A prepared volume
/// holds one plane fewer than this below the frequency 0 along x, the same
/// for every window, so that a volume prepared for one window serves any
/// other.
#ifndef REXLIB_CUDA_MAX_WINDOW_TAPS
	#define REXLIB_CUDA_MAX_WINDOW_TAPS 8U
#endif
