// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rexlib
{

class slice_matching_layout_plan;

namespace cuda
{

/**
 * @brief The groups of axes of a slice matching on a device.
 *
 * The hypotheses of a matching are the product of the four groups. For
 * each element of the pairing the rows, an image and a shift each, meet
 * the columns, a slice each.
 */
enum class slice_matching_group
{
	/// The slice axes along which an input of a row also steps: images
	/// with their own orientations.
	pairing = 0,
	/// The other slice axes: the orientations the rows share.
	columns = 1,
	/// The other axes along which an input of an image steps.
	images = 2,
	/// The axes left.
	shifts = 3
};

/// The groups of axes of a matching.
constexpr std::size_t slice_matching_group_count = 4;

/**
 * @brief The columns of the table of offsets of a matching.
 *
 * The first ten count samples of an operand from its start. The last two
 * count elements of an input.
 */
enum class slice_matching_column
{
	/// The marks of the hypotheses.
	mark = 0,
	/// The first accumulator.
	accumulator_0 = 1,
	/// The first output.
	output_0 = 2,
	/// The second accumulator, if there is one.
	accumulator_1 = 3,
	/// The second output, if there is one.
	output_1 = 4,
	/// The images.
	image = 5,
	/// The parameters of the transfer of an image, if it has any.
	transfer = 6,
	/// The radial weights.
	radial = 7,
	/// The shifts.
	shift = 8,
	/// The transforms.
	transform = 9,
	/// The position of the volume among the volumes of its operand.
	volume_index = 10,
	/// The position of the radial weights among those of their operand.
	radial_index = 11
};

/// The columns of the table of offsets.
constexpr std::size_t slice_matching_column_count = 12;

/// The columns that count samples, from the first.
constexpr std::size_t slice_matching_sample_column_count = 10;

/// The accumulators, and the outputs, a matching has at most.
constexpr std::size_t slice_matching_max_outputs = 2;

/**
 * @brief Which input of a matching is which.
 */
struct slice_matching_inputs
{
	/// Stands for the input an operation does not have.
	static constexpr std::size_t none = static_cast<std::size_t>(-1);

	/// The accumulators, which the outputs have the shapes of, the first
	/// ones of the inputs: none past the last.
	std::array<std::size_t, slice_matching_max_outputs> accumulators;
	/// The marks of the hypotheses: a hypothesis whose mark is the
	/// skipping mark of the statistic adds nothing. It may be an
	/// accumulator.
	std::size_t mark;
	std::size_t image;
	std::size_t volume;
	std::size_t transform;
	std::size_t shift;
	/// The parameters of the transfer, or none.
	std::size_t transfer;
	std::size_t radial;
};

/**
 * @brief The shape of a tile of the product: the rows and the columns a
 * block multiplies.
 */
struct slice_matching_tile
{
	std::int32_t rows;
	std::int32_t columns;
};

/**
 * @brief What a launch of a matching works on at once: a range of each of
 * the pairing, the columns and the row groups.
 *
 * The runs of a matching are in order, and those of a range of slices, a
 * range of the pairing and of the columns, follow each other.
 */
struct slice_matching_run
{
	std::int64_t first_pairing;
	std::int64_t pairing_count;
	std::int64_t first_column;
	std::int64_t column_count;
	std::int64_t first_row_group;
	std::int64_t row_group_count;
	/// Whether it is the first run of its range of slices, which extracts
	/// them.
	bool extracts;
};

/**
 * @brief The bytes of each scratch array of a matching, for its largest
 * run.
 */
struct slice_matching_scratch_sizes
{
	/// Per slice of a run: whether a hypothesis uses it.
	std::size_t used;
	/// Per slice of a run: what its samples share, slice_state_bytes each.
	std::size_t slice_states;
	/// Per slice of a run, its samples, padded.
	std::size_t slices;
	/// Per image of a run: the state of its transfer, row_state_bytes each.
	std::size_t row_states;
	/// Per image of a run, its samples, padded: what the product reads.
	std::size_t row_samples;
	/// Per image of a run, the weights of the power of a slice, padded.
	std::size_t row_weights;
	/// Per image of a run: the samples up to its last shell.
	std::size_t row_ends;
	/// The phase tables of the shifts.
	std::size_t phases;
	/// The arrays of the score, which its statistic measures.
	/// Per image and column of a run: whether a hypothesis is live.
	std::size_t live;
	/// Per row group and column of a run: whether an image of the group
	/// has a live hypothesis.
	std::size_t flags;
	/// Per row group and column of a run: the lists of live columns. For
	/// the shells, per unit and column.
	std::size_t lists;
	/// Per row group and chunk of columns of a run: the counts of live
	/// columns, and the total. For the shells, per unit.
	std::size_t counts;
	/// Per image, column and part: the parts of the power.
	std::size_t power_parts;
	/// Per hypothesis and part: the parts of the cross term.
	std::size_t cross_parts;
	/// Per kept element and reduced column of a run: the sums of the rows.
	/// None when no axis of the slices is reduced.
	std::size_t column_sums;
	/// The arrays of the shells, which their statistic measures.
	/// Per unit, column and reduced shift of a run: the mark.
	std::size_t marks;
	/// Per unit and column of a run: the sum of its live marks, in double.
	std::size_t mark_sums;
	/// Per unit of a run and sample: the cross term and the power its
	/// hypotheses add.
	std::size_t terms;
	/// Per unit of a run, output and shell: the sum of its terms. None
	/// when an element of the outputs is one unit.
	std::size_t unit_shells;
	/// Per element of the radial weights, its last shell; then the widest.
	std::size_t last_shells;
	/// Per element of the outputs: its sums across runs, a value per
	/// sample of the outputs.
	std::size_t sums;

	/**
	 * @brief Add up what a run takes: every array but the last two, which
	 * a launch holds whatever its runs.
	 *
	 * @return std::size_t The bytes.
	 */
	std::size_t get_run_bytes() const noexcept;
};

/**
 * @brief The ranges of a run of a matching, as counts.
 */
struct slice_matching_run_extents
{
	std::int64_t pairing_count;
	std::int64_t column_count;
	std::int64_t row_group_count;
};

class slice_matching_layout;

/**
 * @brief Adds the bytes of the arrays of a statistic to the scratch of a
 * run.
 */
using slice_matching_scratch_measure = void (*)(
	const slice_matching_layout &layout,
	const slice_matching_run_extents &extents,
	slice_matching_scratch_sizes &sizes
);

/**
 * @brief What the statistic of a matching asks of its runs.
 */
struct slice_matching_run_rules
{
	/// The tiles of its product, by ascending rows: rows of images and
	/// shifts by columns of slices. At least one.
	span<const slice_matching_tile> tiles;
	/// Whether the least run holds the columns of a kept element, rather
	/// than a tile of them.
	bool takes_kept_columns;
	/// Measures the arrays of the statistic.
	slice_matching_scratch_measure measure;
};

/**
 * @brief How a device lays out a slice matching: its groups, its table of
 * offsets, the tile of its product, the parts of its samples and its runs.
 *
 * It is made of the shapes of the operands alone, so a program makes it
 * once and launches with it whatever the operands hold.
 *
 * **Groups.** The plan sorts the axes of the frame into slices, images and
 * shifts. Here the slice axes split in two: those along which an input of
 * a row steps (the image, its transfer, the radial weights, the shift) are
 * the pairing, and the rest are the columns. An element of a group counts
 * its kept axes first and then its reduced ones, each in the order of the
 * frame with the last axis fastest: it is `kept * reduced_count + reduced`.
 * The scores hold an element per kept element, and the reduced ones add up
 * into it.
 *
 * **Offsets.** The table holds a row of slice_matching_column_count values
 * per element of each group. The offset of an operand at a hypothesis is
 * the sum of its values at the four elements. The rows of the pairing
 * carry where each operand starts.
 *
 * **Tile.** With T shifts per image, the tile is the smallest of those
 * given with as many rows, or the largest. A row group is as many images
 * as fill its rows, at least one, and among the images of one kept element
 * when images are reduced. The images of a row group share a list of
 * columns.
 *
 * **Parts.** The samples of a slice (slice_samples) are cut in stretches
 * of a fixed length, which a block sums in the type of the operands. The
 * arrays of samples are padded to whole strides of sample_stride, which a
 * block reads at once.
 *
 * **Marks.** A hypothesis whose mark is that of the statistic's skipped
 * hypotheses adds nothing. Where the marks do not step along the reduced
 * axes of a group, as the scores to add to, any reduced element of a kept
 * one reads the mark of all (get_mark_step()).
 *
 * **Runs.** A run fits the scratch given, the statistic's arrays included,
 * unless its smallest form does not: a row group against a tile of
 * columns, or against the columns of a kept element where the statistic
 * takes those. A range of slices is cut
 * first, since extracting them is dear, and then its row groups. A cut
 * falls between kept elements where a run can hold a whole one; where
 * none can, the sums of an element are kept across runs (accumulates()).
 *
 * **No hypothesis.** A reduced axis of the slices without elements counts
 * in no group, and the layout then has no run and keeps the sums, which
 * are those of no run: the scores to add to. Neither has it a run when a
 * kept axis has no element, and then there is no score.
 */
class slice_matching_layout
{
public:
	/// The columns a thread counts and lists at once.
	static constexpr std::int64_t list_chunk = 128;

	/// The samples a block of the product or of the power reads at once.
	static constexpr std::int64_t sample_stride = 16;

	/// The blocks a grid takes along its second and third axes.
	static constexpr std::int64_t max_grid_extent = 65535;

	/// The bytes of the scratch a slice keeps what its samples share in:
	/// its frame in its volume and the translation of its transform.
	static constexpr std::int64_t slice_state_bytes = 96;

	/// The bytes of the scratch an image keeps the state of its transfer
	/// in, which bounds what a transfer may keep per image.
	static constexpr std::int64_t row_state_bytes = 64;

	/**
	 * @brief Lay out a matching.
	 *
	 * @param plan The plan of its operands.
	 * @param inputs Which input is which.
	 * @param real_size The bytes of the real type of the samples.
	 * @param rules What the statistic asks of the runs.
	 * @param part_samples The samples of a part: whole strides, and at
	 * least one.
	 * @param scratch_bytes The scratch a run may take.
	 *
	 * @throws std::invalid_argument If there is no tile or a part is not
	 * of whole strides.
	 */
	slice_matching_layout(
		const slice_matching_layout_plan &plan,
		const slice_matching_inputs &inputs,
		std::size_t real_size,
		const slice_matching_run_rules &rules,
		std::size_t part_samples,
		std::size_t scratch_bytes
	);

	/**
	 * @brief Get the number of elements of a group.
	 *
	 * @param group The group.
	 * @return std::int64_t The kept elements times the reduced ones.
	 */
	std::int64_t get_count(slice_matching_group group) const noexcept;

	/**
	 * @brief Get the number of reduced elements of a group per kept one.
	 *
	 * @param group The group.
	 * @return std::int64_t The count, 1 if no axis of the group is reduced.
	 */
	std::int64_t get_reduced_count(slice_matching_group group) const noexcept;

	/**
	 * @brief Get the table of offsets.
	 *
	 * @return span<const std::int64_t> The rows of the pairing, then those
	 * of the columns, the images and the shifts.
	 */
	span<const std::int64_t> get_offsets() const noexcept;

	/**
	 * @brief Get where the rows of a group start in the table.
	 *
	 * @param group The group.
	 * @return std::int64_t The index of the first value of its first row.
	 */
	std::int64_t get_start(slice_matching_group group) const noexcept;

	/**
	 * @brief Get the tile of the product.
	 *
	 * @return slice_matching_tile The tile.
	 */
	slice_matching_tile get_tile() const noexcept;

	/**
	 * @brief Get the images among which row groups form.
	 *
	 * @return std::int64_t The reduced images of a kept one when images
	 * are reduced, and all the images otherwise.
	 */
	std::int64_t get_image_span() const noexcept;

	/**
	 * @brief Get the images of a row group.
	 *
	 * @return std::int64_t The images G. The last row group of a span may
	 * hold fewer.
	 */
	std::int64_t get_row_group_images() const noexcept;

	/**
	 * @brief Get the number of row groups of an element of the pairing.
	 *
	 * @return std::int64_t The count.
	 */
	std::int64_t get_row_group_count() const noexcept;

	/**
	 * @brief Get the first image of a row group.
	 *
	 * @param row_group The row group, or the count of them.
	 * @return std::int64_t The image, or the count of images.
	 */
	std::int64_t get_first_image(std::int64_t row_group) const noexcept;

	/**
	 * @brief Get the extent of a slice.
	 *
	 * @return std::int64_t The extent n along each axis.
	 */
	std::int64_t get_slice_extent() const noexcept;

	/**
	 * @brief Get the number of samples of a slice.
	 *
	 * @return std::int64_t The count K.
	 */
	std::int64_t get_sample_count() const noexcept;

	/**
	 * @brief Get the number of samples an array holds per slice.
	 *
	 * @return std::int64_t The samples, rounded up to whole strides.
	 */
	std::int64_t get_padded_sample_count() const noexcept;

	/**
	 * @brief Get the samples of a part.
	 *
	 * @return std::int64_t The count. The last part may hold fewer.
	 */
	std::int64_t get_part_samples() const noexcept;

	/**
	 * @brief Get the number of parts of the samples.
	 *
	 * @return std::int64_t The count.
	 */
	std::int64_t get_part_count() const noexcept;

	/**
	 * @brief Tell whether each row has phase tables of its own.
	 *
	 * @return bool False when the shifts step along the axes of their
	 * group alone, so that a table per shift serves every run.
	 */
	bool has_row_phases() const noexcept;

	/**
	 * @brief Get the runs.
	 *
	 * @return span<const slice_matching_run> The runs, in order. None when
	 * there is no hypothesis.
	 */
	span<const slice_matching_run> get_runs() const noexcept;

	/**
	 * @brief Tell whether the sums of an element are kept across runs.
	 *
	 * @return bool Whether some element has hypotheses in several runs, or
	 * there are scores and no hypothesis.
	 */
	bool accumulates() const noexcept;

	/**
	 * @brief Get the bytes of each scratch array.
	 *
	 * @return const slice_matching_scratch_sizes& The sizes for the largest
	 * run. Without runs, the sums alone.
	 */
	const slice_matching_scratch_sizes& get_scratch_sizes() const noexcept;

	/**
	 * @brief Get the number of elements of the radial weights.
	 *
	 * @return std::int64_t The count.
	 */
	std::int64_t get_radial_count() const noexcept;

	/**
	 * @brief Get the number of volumes.
	 *
	 * @return std::int64_t The count.
	 */
	std::int64_t get_volume_count() const noexcept;

	/**
	 * @brief Get the bytes of the real type of the samples.
	 *
	 * @return std::int64_t The size.
	 */
	std::int64_t get_real_size() const noexcept;

	/**
	 * @brief Get the step between the reduced elements of a group whose
	 * marks may differ.
	 *
	 * @param group The group.
	 * @return std::int64_t The reduced count of the group where the marks
	 * do not step along any of its reduced axes, and 1 otherwise.
	 */
	std::int64_t get_mark_step(slice_matching_group group) const noexcept;

private:
	slice_matching_scratch_sizes measure(
		std::int64_t pairing_count,
		std::int64_t column_count,
		std::int64_t row_group_count
	) const noexcept;

	void plan_runs(std::size_t scratch_bytes);

	std::array<std::int64_t, slice_matching_group_count> m_counts;
	std::array<std::int64_t, slice_matching_group_count> m_reduced_counts;
	std::array<std::int64_t, slice_matching_group_count> m_starts;
	std::array<std::int64_t, slice_matching_group_count> m_mark_steps;
	std::vector<std::int64_t> m_offsets;
	slice_matching_tile m_tile;
	std::int64_t m_image_span;
	std::int64_t m_row_group_images;
	std::int64_t m_span_row_groups;
	std::int64_t m_slice_extent;
	std::int64_t m_sample_count;
	std::int64_t m_part_samples;
	std::int64_t m_real_size;
	std::int64_t m_radial_count;
	std::int64_t m_volume_count;
	std::int64_t m_output_count;
	/// The samples of the outputs per element.
	std::int64_t m_element_size;
	slice_matching_scratch_measure m_measure;
	bool m_takes_kept_columns;
	bool m_row_phases;
	bool m_accumulates;
	std::vector<slice_matching_run> m_runs;
	slice_matching_scratch_sizes m_scratch_sizes;
};

} // namespace cuda
} // namespace rexlib
