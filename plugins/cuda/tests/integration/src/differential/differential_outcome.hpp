// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "comparison_report.hpp"

#include <rexlib/core/span.hpp>

#include <string>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief What became of one run of a case on two contexts.
 */
class differential_outcome
{
public:
	/**
	 * @brief What became of the run.
	 */
	enum class kind
	{
		/// Both contexts ran the operation and their outputs were compared.
		compared,
		/// Neither context has a program for the operation.
		unsupported,
		/// The run went wrong: a context threw, or only one of them has a
		/// program.
		failed,
	};

	/**
	 * @brief Make the outcome of a run whose outputs were compared.
	 *
	 * @param reports The comparison of each output.
	 * @return differential_outcome The outcome.
	 */
	static differential_outcome make_compared(
		std::vector<comparison_report> reports
	);

	/**
	 * @brief Make the outcome of a run neither context has a program for.
	 *
	 * @return differential_outcome The outcome.
	 */
	static differential_outcome make_unsupported();

	/**
	 * @brief Make the outcome of a run that went wrong.
	 *
	 * @param reason What went wrong.
	 * @return differential_outcome The outcome.
	 */
	static differential_outcome make_failed(std::string reason);

	differential_outcome(const differential_outcome &other) = default;
	differential_outcome(differential_outcome &&other) noexcept = default;
	~differential_outcome() = default;

	differential_outcome& operator=(const differential_outcome &other) =
		default;
	differential_outcome& operator=(differential_outcome &&other) noexcept =
		default;

	/**
	 * @brief Get what became of the run.
	 *
	 * @return kind The kind of outcome.
	 */
	kind get_kind() const noexcept;

	/**
	 * @brief Get the comparison of each output.
	 *
	 * @return span<const comparison_report> The reports, none unless the
	 * outputs were compared.
	 */
	span<const comparison_report> get_reports() const noexcept;

	/**
	 * @brief Check whether the contexts agree.
	 *
	 * @return true Every output agrees, or neither context has a program.
	 * @return false An output differs, or the run failed.
	 */
	bool agrees() const noexcept;

	/**
	 * @brief Describe the outcome: each output's report, or what went
	 * wrong.
	 *
	 * @return std::string The description.
	 */
	std::string describe() const;

private:
	kind m_kind;
	std::vector<comparison_report> m_reports;
	std::string m_reason;

	differential_outcome(
		kind outcome_kind,
		std::vector<comparison_report> reports,
		std::string reason
	);
};

} // namespace cuda
} // namespace rexlib
