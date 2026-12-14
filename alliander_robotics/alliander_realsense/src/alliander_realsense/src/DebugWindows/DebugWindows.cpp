// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "DebugWindows/DebugWindows.hpp"

#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <sstream>
#include <string>

namespace debug_windows {
cv::Mat Controller::labelled(const cv::Mat& gray, const std::string& label,
                             std::int32_t height) {
  cv::Mat small;
  const double scale = static_cast<double>(height) / gray.rows;
  cv::resize(gray, small, cv::Size(), scale, scale, cv::INTER_AREA);
  cv::putText(small, label, cv::Point(8, 22), cv::FONT_HERSHEY_SIMPLEX, 0.6,
              cv::Scalar(255), 1);
  return small;
}

void Controller::add_sliders(DetectorParams& params) {
  add_slider("Bil diameter", params.preprocess.bilateral_diameter, 30);
  add_slider("Bil sigmaColor", params.preprocess.bilateral_sigma_color, 500);
  add_slider("Bil sigmaSpace", params.preprocess.bilateral_sigma_space, 500);
  add_slider("Sobel kernel", params.preprocess.sobel_kernel_size, 7);
  add_slider("Sobel gain %", params.preprocess.sobel_gain_percent, 1000);
  add_slider("Erode kernel", params.preprocess.erode_kernel_size, 15);
  add_slider("Erode shape", params.preprocess.erode_kernel_shape, 2);
  add_slider("Erode iter", params.preprocess.erode_iterations, 10);
  add_slider("Grad kernel", params.preprocess.gradient_kernel_size, 15);
  add_slider("Grad shape", params.preprocess.gradient_kernel_shape, 2);
  add_slider("Grad iter", params.preprocess.gradient_iterations, 10);
  add_slider("Min area permille", params.candidate.min_area_permille, 100);
  add_slider("Close kernel", params.candidate.close_kernel_size, 15);
  add_slider("Profile bins", params.profile.bins, 300);
  add_slider("Profile smooth", params.profile.smoothing_window, 25);
  add_slider("Handle min %", params.profile.handle_min_percent, 100);
  add_slider("Shaft max %", params.profile.shaft_max_percent, 100);
  add_slider("Aspect min x0.1", params.screwdriver.min_aspect_ratio_tenths,
             300);
  add_slider("Aspect max x0.1", params.screwdriver.max_aspect_ratio_tenths,
             500);
  add_slider("Fill max %", params.screwdriver.max_fill_percent, 100);
  add_slider("Shaft width min %", params.screwdriver.min_shaft_width_percent,
             100);
  add_slider("Shaft width max %", params.screwdriver.max_shaft_width_percent,
             100);
  add_slider("Shaft len min %", params.screwdriver.min_shaft_length_percent,
             100);
  add_slider("Shaft len max %", params.screwdriver.max_shaft_length_percent,
             100);
  add_slider("Handle len min %", params.screwdriver.min_handle_length_percent,
             100);
  add_slider("Handle len max %", params.screwdriver.max_handle_length_percent,
             100);
  add_slider("Gap max %", params.screwdriver.max_gap_percent, 100);
}

Controller::Controller(DetectorParams& params) {
  cv::namedWindow(settings_window, cv::WINDOW_NORMAL);
  cv::namedWindow(stages_window, cv::WINDOW_NORMAL);
  cv::namedWindow(candidates_window, cv::WINDOW_NORMAL);
  cv::namedWindow(profile_window, cv::WINDOW_NORMAL);
  cv::namedWindow(result_window, cv::WINDOW_NORMAL);
  cv::namedWindow(humans_window, cv::WINDOW_NORMAL);
  add_sliders(params);
}

Controller::~Controller() {
  cv::destroyWindow(settings_window);
  cv::destroyWindow(stages_window);
  cv::destroyWindow(candidates_window);
  cv::destroyWindow(profile_window);
  cv::destroyWindow(result_window);
  cv::destroyWindow(humans_window);
}

void Controller::show_output(const cv::Mat& frame,
                             const DetectorOutput& output) {
  constexpr std::uint16_t height = 450;
  const PreprocessResult& stages = output.stages;
  cv::Mat montage;
  cv::hconcat(
      std::vector<cv::Mat>{labelled(stages.smoothed, "1 smoothed", height),
                           labelled(stages.edges, "2 sobel", height),
                           labelled(stages.gradient, "3 gradient", height),
                           labelled(stages.binary, "4 binary", height)},
      montage);
  cv::imshow(stages_window, montage);

  cv::Mat candidates = frame.clone();
  draw_candidates(candidates, output.candidates);
  for (size_t i = 0; i < output.candidates.size(); ++i) {
    draw_profile_parts(candidates, output.candidates[i], output.profiles[i]);
  }
  cv::imshow(candidates_window, candidates);
  cv::imshow(profile_window, draw_profile_plot(output.profiles));

  cv::Mat result = frame.clone();
  draw_detections(result, output.detections);
  cv::imshow(result_window, result);
}

void Controller::show_human_detections(
    const cv::Mat& frame, const std::vector<cv::Rect>& people) const {
  cv::Mat result = frame.clone();
  for (const cv::Rect& person : people) {
    cv::rectangle(result, person, cv::Scalar(0, 255, 0), 2);
    cv::putText(result, "HUMAN (motion)", cv::Point(person.x, person.y - 8),
                cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0, 255, 0), 2);
  }
  cv::imshow(humans_window, result);
}

std::int32_t Controller::wait_key(std::int32_t delay_ms) const {
  return cv::waitKey(delay_ms);
}

void Controller::draw_candidates(cv::Mat& display,
                                 const std::vector<Candidate>& candidates) {
  for (size_t i = 0; i < candidates.size(); ++i) {
    const Candidate& c = candidates[i];

    cv::drawContours(display, std::vector<std::vector<cv::Point>>{c.contour}, 0,
                     cv::Scalar(0, 200, 0), 2);

    cv::Point2f corners[4];
    c.box.points(corners);
    for (std::uint8_t j = 0; j < 4; ++j) {
      cv::line(display, corners[j], corners[(j + 1) % 4],
               cv::Scalar(0, 200, 255), 2);
    }

    std::ostringstream label;
    label << "#" << i + 1 << " AR " << std::fixed << std::setprecision(1)
          << c.aspect_ratio << " fill " << std::setprecision(2) << c.fill_ratio;
    cv::putText(display, label.str(),
                cv::Point(c.box.center) + cv::Point(10, 0),
                cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0, 0, 255), 2);
  }
}

void Controller::draw_profile_parts(cv::Mat& display,
                                    const Candidate& candidate,
                                    const ProfileResult& profile) {
  if (profile.widths.empty()) {
    return;
  }
  const double bins = static_cast<double>(profile.widths.size());
  const cv::Point2f center = candidate.box.center;

  const auto position = [&](double bin) {
    const double offset = (bin / bins - 0.5) * candidate.length;
    return center + candidate.axis * static_cast<float>(offset);
  };
  const auto draw_part = [&](std::int32_t begin, std::int32_t end,
                             const cv::Scalar& color, const std::string& name) {
    const cv::Point2f from = position(begin);
    const cv::Point2f to = position(end + 1);
    cv::line(display, from, to, color, 8);
    cv::putText(display, name, cv::Point((from + to) * 0.5f) + cv::Point(10, 0),
                cv::FONT_HERSHEY_SIMPLEX, 0.7, color, 2);
  };

  if (profile.has_shaft) {
    draw_part(profile.shaft_begin, profile.shaft_end, cv::Scalar(255, 128, 0),
              "shaft");
  }
  if (profile.has_handle) {
    draw_part(profile.handle_begin, profile.handle_end, cv::Scalar(0, 128, 255),
              "handle");
  }
}

cv::Mat Controller::draw_profile_plot(
    const std::vector<ProfileResult>& profiles) {
  constexpr std::uint16_t plot_width = 600;
  constexpr std::uint8_t row_height = 150;
  constexpr std::uint8_t text_height = 28;

  if (profiles.empty()) {
    cv::Mat empty = cv::Mat::zeros(60, plot_width, CV_8UC3);
    cv::putText(empty, "no candidates", cv::Point(10, 35),
                cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(200, 200, 200), 1);
    return empty;
  }

  std::vector<cv::Mat> rows;
  for (size_t i = 0; i < profiles.size(); ++i) {
    const ProfileResult& p = profiles[i];
    cv::Mat row = cv::Mat::zeros(row_height + text_height, plot_width, CV_8UC3);
    if (!p.widths.empty()) {
      const double bins = static_cast<double>(p.widths.size());
      const double max_width =
          *std::max_element(p.widths.begin(), p.widths.end());
      const auto x = [&](double bin) {
        return static_cast<std::int32_t>(bin / bins * plot_width);
      };

      if (p.has_shaft) {
        cv::rectangle(row, cv::Point(x(p.shaft_begin), 0),
                      cv::Point(x(p.shaft_end + 1), row_height - 1),
                      cv::Scalar(90, 45, 0), cv::FILLED);
      }
      if (p.has_handle) {
        cv::rectangle(row, cv::Point(x(p.handle_begin), 0),
                      cv::Point(x(p.handle_end + 1), row_height - 1),
                      cv::Scalar(0, 45, 90), cv::FILLED);
      }

      std::vector<cv::Point> line;
      for (size_t b = 0; b < p.widths.size(); ++b) {
        const std::int32_t y = row_height - 1 -
                               static_cast<std::int32_t>(
                                   p.widths[b] / max_width * (row_height - 10));
        line.emplace_back(x(static_cast<double>(b) + 0.5), y);
      }
      cv::polylines(row, line, false, cv::Scalar(255, 255, 255), 2);
    }

    std::ostringstream text;
    text << "#" << i + 1 << " handle " << std::fixed << std::setprecision(0)
         << p.handle_width << "px shaft " << p.shaft_width << "px ratio "
         << std::setprecision(2) << p.shaft_width_ratio << " gap "
         << std::setprecision(0) << p.gap_length << "px";
    cv::putText(row, text.str(), cv::Point(6, row_height + 20),
                cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 255), 1);
    rows.push_back(row);
  }
  cv::Mat plot;
  cv::vconcat(rows, plot);
  return plot;
}

void Controller::draw_detections(cv::Mat& display,
                                 const std::vector<Detection>& detections) {
  const cv::Scalar green(0, 200, 0);
  const cv::Scalar red(0, 0, 255);

  for (const Detection& d : detections) {
    const std::vector<std::vector<cv::Point>> contour{d.candidate.contour};
    if (d.is_screwdriver) {
      cv::drawContours(display, contour, 0, green, 3);
      const cv::Point2f handle_end =
          d.tip - d.direction * static_cast<float>(d.candidate.length);
      cv::arrowedLine(display, handle_end, d.tip, green, 3, cv::LINE_8, 0,
                      0.05);
      cv::circle(display, d.tip, 8, cv::Scalar(255, 0, 0), cv::FILLED);
      const cv::Point center(d.handle_center);
      const cv::Scalar marker(255, 0, 255);
      cv::drawMarker(display, center, marker, cv::MARKER_CROSS, 40, 3);
      cv::circle(display, center, 14, marker, 3);
      std::ostringstream coordinates;
      coordinates << "(" << center.x << ", " << center.y << ")";
      cv::putText(display, coordinates.str(), center + cv::Point(20, 40),
                  cv::FONT_HERSHEY_SIMPLEX, 0.8, marker, 2);
      cv::putText(display, "SCREWDRIVER",
                  cv::Point(d.candidate.box.center) + cv::Point(20, 0),
                  cv::FONT_HERSHEY_SIMPLEX, 0.9, green, 2);
    } else {
      cv::drawContours(display, contour, 0, red, 2);
      cv::putText(display, d.reject_reason,
                  cv::Point(d.candidate.box.center) + cv::Point(20, 0),
                  cv::FONT_HERSHEY_SIMPLEX, 0.6, red, 2);
    }
  }
}
}  // namespace debug_windows
