// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "ScrewdriverClassifier.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <string>

namespace {
std::string out_of_range(const std::string& name, double value, double min,
                         double max, const std::string& unit) {
  if (value >= min && value <= max) {
    return "";
  }
  std::ostringstream text;
  text << std::fixed << std::setprecision(1) << name << " " << value << unit
       << " not in " << min << "-" << max << unit;
  return text.str();
}

std::string find_reject_reason(const Candidate& c, const ProfileResult& p,
                               const ScrewdriverParams& params) {
  if (!p.has_shaft || !p.has_handle) {
    return p.has_handle ? "no shaft found" : "no handle found";
  }

  const double fill_percent = c.fill_ratio * 100.0;
  const double shaft_length_percent = p.shaft_length / c.length * 100.0;
  const double handle_length_percent = p.handle_length / c.length * 100.0;
  const double gap_percent = p.gap_length / c.length * 100.0;

  const std::string reasons[] = {
      out_of_range("aspect ratio", c.aspect_ratio,
                   params.min_aspect_ratio_tenths / 10.0,
                   params.max_aspect_ratio_tenths / 10.0, ""),
      out_of_range("fill", fill_percent, 0.0, params.max_fill_percent, "%"),
      out_of_range("shaft/handle width", p.shaft_width_ratio * 100.0,
                   params.min_shaft_width_percent,
                   params.max_shaft_width_percent, "%"),
      out_of_range("shaft length", shaft_length_percent,
                   params.min_shaft_length_percent,
                   params.max_shaft_length_percent, "%"),
      out_of_range("handle length", handle_length_percent,
                   params.min_handle_length_percent,
                   params.max_handle_length_percent, "%"),
      out_of_range("gap", gap_percent, 0.0, params.max_gap_percent, "%"),
  };
  auto it =
      std::find_if(std::begin(reasons), std::end(reasons),
                   [](const std::string& reason) { return !reason.empty(); });
  if (it != std::end(reasons)) {
    return *it;
  }
  return "";
}
}  // namespace

Detection ScrewdriverClassifier::classify(
    const Candidate& candidate, const ProfileResult& profile,
    const ScrewdriverParams& params) const {
  Detection detection;
  detection.candidate = candidate;
  detection.profile = profile;
  detection.reject_reason = find_reject_reason(candidate, profile, params);
  detection.is_screwdriver = detection.reject_reason.empty();

  if (detection.is_screwdriver) {
    const float tip_side = profile.shaft_before_handle ? -1.0f : 1.0f;
    detection.direction = candidate.axis * tip_side;
    detection.tip =
        candidate.box.center +
        detection.direction * static_cast<float>(candidate.length / 2.0);

    const double bins = static_cast<double>(profile.widths.size());
    const double handle_middle_bin =
        (profile.handle_begin + profile.handle_end + 1) / 2.0;
    detection.handle_center =
        candidate.box.center +
        candidate.axis * static_cast<float>((handle_middle_bin / bins - 0.5) *
                                            candidate.length);
  }
  return detection;
}
