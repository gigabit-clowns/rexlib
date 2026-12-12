// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduction_subject.hpp"

#include "../differential/differential_run.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Check reductions on every type they admit, along every set of
 * axes of a small array, kept or not, wherever their operands lie.
 * Subjects that cannot keep their axes are checked without keeping them,
 * and subjects along one axis only along each axis.
 *
 * The axis sets are each axis, adjacent and non-adjacent pairs, every axis
 * and none; the layouts those of the layout sweep in the memories of the
 * device's context. Each subject must admit as many types as it says.
 *
 * @param runner Runs the cases.
 * @param subjects The reductions.
 */
void check_reduction_across_layouts(
	const differential_run &runner,
	span<const reduction_subject> subjects
);

/**
 * @brief Check reductions along axes without elements, and of arrays
 * without elements to keep, on every type they admit, for the subjects
 * that admit empty axes; along one axis only for the subjects that take
 * one.
 *
 * @param runner Runs the cases.
 * @param subjects The reductions.
 */
void check_reduction_over_empty_axes(
	const differential_run &runner,
	span<const reduction_subject> subjects
);

/**
 * @brief Check reductions of pairs of notable values, on every type they
 * admit.
 *
 * Each pair is reduced on its own, so that a NaN or an infinity spoils one
 * output element only. The pairs are those of each notable value with the
 * values some steps after it.
 *
 * @param runner Runs the cases.
 * @param subjects The reductions.
 */
void check_reduction_on_notable_values(
	const differential_run &runner,
	span<const reduction_subject> subjects
);

/**
 * @brief Check reductions of large arrays on some types: long lines, many
 * outputs, lines split across a merge, and more axes than a kernel takes,
 * none of them merging, reduced and kept; along one axis only for the
 * subjects that take one.
 *
 * The values come from each subject's domain for large arrays: by
 * default whole numbers small enough that every fold of a line is exact on
 * both sides, so that the comparison is exact where the tolerance finds it
 * so.
 *
 * @param runner Runs the cases.
 * @param subjects The reductions.
 * @param types The input types; a subject is checked on those it admits
 * and has a domain for.
 */
void check_reduction_on_large_arrays(
	const differential_run &runner,
	span<const reduction_subject> subjects,
	span<const numerical_type> types
);

} // namespace cuda
} // namespace rexlib
