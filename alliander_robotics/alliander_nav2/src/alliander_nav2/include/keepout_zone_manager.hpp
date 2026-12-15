// SPDX-FileCopyrightText: Alliander N. V.
//
// SPDX-License-Identifier: Apache-2.0

#ifndef KEEPOUT_ZONE_MANAGER_HPP_
#define KEEPOUT_ZONE_MANAGER_HPP_

#include <tf2/time.h>
#include <tf2_ros/buffer.h>
#include <tf2_ros/transform_listener.h>

#include <alliander_interfaces/msg/utm_datum.hpp>
#include <alliander_interfaces/srv/manage_keepout_zones.hpp>
#include <cstdint>
#include <geographic_msgs/msg/geo_path.hpp>
#include <memory>
#include <nav_msgs/msg/occupancy_grid.hpp>
#include <opencv2/core.hpp>
#include <rclcpp/rclcpp.hpp>
#include <utility>
#include <vector>

using alliander_interfaces::msg::UTMDatum;
using alliander_interfaces::srv::ManageKeepoutZones;
using geographic_msgs::msg::GeoPath;
using nav_msgs::msg::OccupancyGrid;

/// Class to manage keepout zones in the navigation costmap.
class KeepoutZoneManager : public rclcpp::Node {
 public:
  /**
   * @brief Constructor for the KeepoutZoneManager class.
   *
   * Initializes the ROS2 node and its communication interfaces for managing
   * keepout zones.
   */
  KeepoutZoneManager();

 private:
  // Other variables:
  /// A point represented by its x and y coordinates.
  using Point = std::pair<double, double>;

  /**
   * @brief Stores a keepout zone in GPS and local coordinates.
   *
   * The GPS zone contains geographic coordinates, while the local zone contains
   * coordinates transformed into the local UTM reference frame.
   */
  struct StoredZones {
    /// Unique ID of the zone.
    std::uint64_t id;
    /// Zone's contour represented by GPS latitude and longitude coordinates.
    cv::Mat gps;
    /// Zone's contour represented by local x and y coordinates.
    cv::Mat local;
  };

  // ROS2 communication variables:
  /// Subscriber that receives the UTM configuration.
  rclcpp::Subscription<UTMDatum>::SharedPtr utm_sub_;
  /// Publisher that publishes the keepout zone occupancy grid.
  rclcpp::Publisher<OccupancyGrid>::SharedPtr keepout_zone_pub_;
  /// Service that adds or removes keepout zones.
  rclcpp::Service<ManageKeepoutZones>::SharedPtr manage_zones_srv_;

  // UTM configuration variables:
  /// UTM zone and hemisphere information used for coordinate conversions.
  UTMDatum utm_datum_{};
  /// Indicates whether the UTM datum has been initialized.
  bool utm_datum_initialized_{false};

  // Costmap configuration variables:
  /// Resolution of the keepout zone occupancy grid in metres per cell.
  double resolution_{0.01};
  /// Maximum allowed area of the keepout grid in square metres.
  double max_grid_area_m2_{5000.0};
  /// Width of the keepout zone occupancy grid in cells.
  int width_{1};
  /// Height of the keepout zone occupancy grid in cells.
  int height_{1};

  /// X-coordinate of the occupancy grid origin in the local reference frame.
  double grid_origin_x_{0.0};
  /// Y-coordinate of the occupancy grid origin in the local reference frame.
  double grid_origin_y_{0.0};

  /// ID to assign to the next newly created zone.
  std::uint64_t next_zone_id_{1};

  // Keepout zone data:
  /// Occupancy grid data representing the keepout zone mask.
  std::vector<int8_t> mask_data_;
  /// Contours defining the stored keepout zones in GPS and local coordinates.
  std::vector<StoredZones> zones_;

  // Wait for TF
  /// TF buffer.
  std::shared_ptr<tf2_ros::Buffer> tf_buffer_;
  /// TF listener
  std::shared_ptr<tf2_ros::TransformListener> tf_listener_;

  /// Timer that waits for the required TF transforms.
  rclcpp::TimerBase::SharedPtr initial_mask_timer_;

  /// Prevent publishing the initial mask before TF is ready.
  bool initial_mask_published_{false};

  /**
   * @brief Checks whether the TF UTM transform is available.
   */
  void waitForUtmTransform();

  /**
   * @brief Callback that processes incoming UTM configuration messages.
   * @param msg UTM datum message containing the zone and hemisphere
   * information.
   */
  void utmCallback(const UTMDatum::SharedPtr msg);

  /**
   * @brief Converts GPS coordinates into x and y coordinates in UTM tf-frame.
   * @param latitude Latitude in degrees.
   * @param longitude Longitude in degrees.
   * @return Point containing the x and y coordinates (UTM tf-frame) in metres.
   */
  Point gpsToUTMCoordinates(double latitude, double longitude)
      const;  // TODO: since the gps topic is now removed, look into renaming
              // the functions with gps in the name

  /**
   * @brief Converts a geographic path into a contour in local coordinates.
   * @param path Geographic path containing the contour's GPS coordinates.
   * @return Contour containing the path points in x and y coordinates (UTM
   * tf-frame).
   */
  cv::Mat geoPathToContour(const GeoPath& path) const;

  /**
   * @brief Rebuilds the occupancy grid to fit all stored zones (within a
   * reasonable size limit, otherwise the zone will be rejected).
   *
   * @return True if the grid was rebuilt successfully, false otherwise.
   */
  bool rebuildMask();

  /**
   * @brief Validates and collects copies of all stored local zone contours.
   *
   * @param contours Vector to which the validated contour copies are added.
   * @return True if all contours are valid, false otherwise.
   */
  bool collectLocalContours(std::vector<cv::Mat>& contours) const;

  /**
   * @brief Fills a single zone contour in the mask using the non-zero rule.
   *
   * @param mask Mask (CV_8SC1) that is modified in place.
   * @param contour Zone contour as integer points in mask cell coordinates.
   * @param value Value written to every cell covered by the contour.
   */
  void fillZone(cv::Mat& mask, const cv::Mat& contour, int value) const;

  /**
   * @brief Creates an occupancy grid containing all provided contours.
   *
   * @param contours Contours to rasterize. Their coordinates are shifted
   *                 relative to the calculated grid origin.
   * @param new_mask Vector containing the generated occupancy grid data.
   * @param new_width Calculated grid width in cells.
   * @param new_height Calculated grid height in cells.
   * @param new_origin_x Calculated grid origin along the X-axis in metres.
   * @param new_origin_y Calculated grid origin along the Y-axis in metres.
   * @return True if the mask was created successfully, false otherwise.
   */
  bool createMask(std::vector<cv::Mat>& contours, std::vector<int8_t>& new_mask,
                  int& new_width, int& new_height, double& new_origin_x,
                  double& new_origin_y) const;

  /**
   * @brief Handles requests to add or remove all remove keepout zones.
   * @param request Request describing the operation and its arguments.
   * @param response Response containing the operation result and affected IDs.
   */
  void manageZonesCallback(
      const std::shared_ptr<ManageKeepoutZones::Request> request,
      std::shared_ptr<ManageKeepoutZones::Response> response);

  /**
   * @brief Handles requests to add keepout zones.
   * @param request Request describing the operation and its arguments.
   * @param response Response containing the operation result and affected IDs.
   */
  void addZones(const std::shared_ptr<ManageKeepoutZones::Request> request,
                std::shared_ptr<ManageKeepoutZones::Response> response);

  /**
   * @brief Handles requests to remove a specific keepout zone.
   * @param request Request describing the operation and its arguments.
   * @param response Response containing the operation result and affected IDs.
   */
  void removeSingleZone(
      const std::shared_ptr<ManageKeepoutZones::Request> request,
      std::shared_ptr<ManageKeepoutZones::Response> response);

  /**
   * @brief Handles requests to remove all keepout zones.
   * @param response Response containing the operation result and affected IDs.
   */
  void removeAllZones(std::shared_ptr<ManageKeepoutZones::Response> response);

  /**
   * @brief Publishes the current keepout zone occupancy grid.
   */
  void publishMask();
};

#endif  // KEEPOUT_ZONE_MANAGER_HPP_
