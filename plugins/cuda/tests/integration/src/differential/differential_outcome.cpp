// SPDX-License-Identifier: GPL-3.0-only

#include "differential_outcome.hpp"

#include <algorithm>
#include <utility>

namespace rexlib
{
namespace cuda
{

differential_outcome::differential_outcome(
	kind outcome_kind,
	std::vector<comparison_report> reports,
	std::string reason
)
	: m_kind(outcome_kind)
	, m_reports(std::move(reports))
	, m_reason(std::move(reason))
{
}

differential_outcome differential_outcome::make_compared(
	std::vector<comparison_report> reports
)
{
	return differential_outcome(kind::compared, std::move(reports), "");
}

differential_outcome differential_outcome::make_unsupported()
{
	return differential_outcome(kind::unsupported, {}, "");
}

differential_outcome differential_outcome::make_failed(std::string reason)
{
	return differential_outcome(kind::failed, {}, std::move(reason));
}

differential_outcome::kind differential_outcome::get_kind() const noexcept
{
	return m_kind;
}

span<const comparison_report>
differential_outcome::get_reports() const noexcept
{
	return make_span(m_reports);
}

bool differential_outcome::agrees() const noexcept
{
	switch (m_kind)
	{
	case kind::compared:
		return std::all_of(
			m_reports.begin(),
			m_reports.end(),
			[] (const comparison_report &report) { return report.agrees(); }
		);
	case kind::unsupported:
		return true;
	case kind::failed:
		break;
	}

	return false;
}

std::string differential_outcome::describe() const
{
	switch (m_kind)
	{
	case kind::compared:
		break;
	case kind::unsupported:
		return "neither context has a program for the operation";
	case kind::failed:
		return m_reason;
	}

	std::string result;
	for (std::size_t i = 0; i < m_reports.size(); ++i)
	{
		result += (i == 0 ? "" : "\n") + std::string("output ") +
			std::to_string(i) + ": " + m_reports[i].describe();
	}

	return result;
}

} // namespace cuda
} // namespace rexlib
