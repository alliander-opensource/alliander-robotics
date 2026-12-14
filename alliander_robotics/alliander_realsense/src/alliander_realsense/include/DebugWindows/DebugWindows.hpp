// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <string>

#include "DetectorParams.hpp"
#include "ScrewdriverDetector.hpp"

namespace debug_windows {

/**
 * @brief Manages the detector's optional OpenCV tuning and visualization
 * windows.
 */
class Controller {
 public:
  /**
   * @brief Create the detector's tuning and visualization windows.
   *
   * @param params Detector parameters that the window sliders control.
   */
  explicit Controller(DetectorParams& params);

  ~Controller();

  /** @brief Show the output of the detector in a window.
   * @param frame The original BGR frame.
   * @param output The result of the detector, including intermediate results.
   */
  void show_output(const cv::Mat& frame, const DetectorOutput& output);

  /**
   * @brief Show the detected people in a window.
   *
   * @param frame to detect human in
   * @param people rect of detected people in the frame
   */
  void show_human_detections(const cv::Mat& frame,
                             const std::vector<cv::Rect>& people) const;

  /**
   * @brief Wait for a key press.
   *
   * @param delay_ms The time to wait in milliseconds. 0 means wait forever.
   * @return The key code of the pressed key, or -1 if no key was pressed.
   */
  std::int32_t wait_key(std::int32_t delay_ms = 30) const;

 private:
  /**
   * @brief Draw the contours of the candidates on the display image.
   *
   * @param display The image to draw on.
   * @param candidates The candidates to draw.
   */
  void draw_candidates(cv::Mat& display,
                       const std::vector<Candidate>& candidates);

  /**
   * @brief Draw the profile parts (shaft and handle) on the display image.
   *
   * @param display The image to draw on.
   * @param candidate The candidate to draw.
   * @param profile The profile of the candidate.
   */
  void draw_profile_parts(cv::Mat& display, const Candidate& candidate,
                          const ProfileResult& profile);

  /**
   * @brief Draw the profile plot of the candidates.
   *
   * @param profiles The profiles of the candidates.
   * @return The image of the profile plot.
   */
  cv::Mat draw_profile_plot(const std::vector<ProfileResult>& profiles);

  /**
   * @brief Draw the detections on the display image.
   *
   * @param display The image to draw on.
   * @param detections The detections to draw.
   */
  void draw_detections(cv::Mat& display,
                       const std::vector<Detection>& detections);

  /**
   * @brief Draw a label on the image.
   *
   * @param gray The image to draw on.
   * @param label The label to draw.
   * @param height The height of the label in pixels.
   * @return The image with the label.
   */
  cv::Mat labelled(const cv::Mat& gray, const std::string& label,
                   std::int32_t height);

  /**
   * @brief Add a slider to the settings window.
   *
   * @param params The parameters to control with the sliders.
   */
  void add_sliders(DetectorParams& params);

  /** @brief Name of the detector-settings window. */
  const std::string settings_window = "Settings";
  /** @brief Name of the preprocessing-stages window. */
  const std::string stages_window = "Stages";
  /** @brief Name of the candidate-contours window. */
  const std::string candidates_window = "Candidates";
  /** @brief Name of the candidate-profile window. */
  const std::string profile_window = "Profile";
  /** @brief Name of the final-detection window. */
  const std::string result_window = "Result";
  /** @brief Name of the human-detection window. */
  const std::string humans_window = "Human detections";

  /**
   * @brief Add a slider to the settings window.
   *
   * @param name The name of the slider.
   * @param value The value to control with the slider.
   * @param max_value The maximum value of the slider.
   */
  template <typename Value>
  void add_slider(const std::string& name, Value& value,
                  std::int32_t max_value) {
    cv::createTrackbar(
        name, settings_window, nullptr, max_value,
        [](std::int32_t new_value, void* user_data) {
          *static_cast<Value*>(user_data) = static_cast<Value>(new_value);
        },
        &value);
    cv::setTrackbarPos(name, settings_window, value);
  }

  /** @brief Whether GUI windows and controls are enabled. */
  bool gui_enabled_ = false;
};

}  // namespace debug_windows
